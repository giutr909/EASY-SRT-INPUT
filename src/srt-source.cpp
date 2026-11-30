// SPDX-License-Identifier: GPL-2.0-or-later
#include <obs-module.h>
#include <util/platform.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

#include "srt-source.hpp"

#define LOG_PREFIX "[easy-srt-input] "
#define slog(level, fmt, ...) blog(level, LOG_PREFIX "'%s': " fmt, obs_source_get_name(source), ##__VA_ARGS__)

namespace {

constexpr int kMixRate = 48000;
constexpr size_t kMixChunk = 1024;
constexpr size_t kMixMaxWait = kMixRate * 4 / 10;

struct Config {
	int mode = SRT_MODE_CALLER;
	std::string host;
	bool ipv6 = false;
	int latency_ms = 120;
	int port = 9000;
	int decoder_delay_ms = 0;
	std::string stream_id;
	std::string passphrase;
	int key_length = 16;
	int audio_track = 0; /* 0 = all, 1..8 = track */
};

/* Sums several stereo float tracks into one stream, aligned by arrival order. */
class AudioMixer {
	struct Track {
		std::vector<float> l, r;
		uint64_t pts = 0;
	};
	std::vector<Track> tracks_;

public:
	explicit AudioMixer(size_t count) : tracks_(count) {}

	void push(size_t idx, const float *l, const float *r, size_t n, uint64_t pts)
	{
		Track &t = tracks_[idx];
		if (t.l.empty())
			t.pts = pts;
		t.l.insert(t.l.end(), l, l + n);
		t.r.insert(t.r.end(), r, r + n);
		if (t.l.size() > kMixRate * 2) { /* keep at most 2 s per track */
			size_t drop = t.l.size() - kMixRate * 2;
			t.l.erase(t.l.begin(), t.l.begin() + drop);
			t.r.erase(t.r.begin(), t.r.begin() + drop);
			t.pts += (uint64_t)drop * 1000000000ULL / kMixRate;
		}
	}

	template<typename F> void drain(F &&emit)
	{
		for (;;) {
			bool all_ready = true, overflow = false;
			for (auto &t : tracks_) {
				if (t.l.size() < kMixChunk)
					all_ready = false;
				if (t.l.size() >= kMixMaxWait)
					overflow = true;
			}
			if (!all_ready && !overflow)
				return;

			float l[kMixChunk] = {}, r[kMixChunk] = {};
			uint64_t ts = UINT64_MAX;
			for (auto &t : tracks_) {
				if (t.l.size() < kMixChunk)
					continue;
				for (size_t i = 0; i < kMixChunk; i++) {
					l[i] += t.l[i];
					r[i] += t.r[i];
				}
				ts = ts < t.pts ? ts : t.pts;
				t.l.erase(t.l.begin(), t.l.begin() + kMixChunk);
				t.r.erase(t.r.begin(), t.r.begin() + kMixChunk);
				t.pts += (uint64_t)kMixChunk * 1000000000ULL / kMixRate;
			}
			if (ts == UINT64_MAX)
				return;
			for (size_t i = 0; i < kMixChunk; i++) {
				l[i] = l[i] > 1.f ? 1.f : (l[i] < -1.f ? -1.f : l[i]);
				r[i] = r[i] > 1.f ? 1.f : (r[i] < -1.f ? -1.f : r[i]);
			}
			emit(l, r, kMixChunk, ts);
		}
	}
};

struct Decoder {
	AVCodecContext *ctx = nullptr;
	AVStream *stream = nullptr;
	int index = -1;
	int mix_slot = -1; /* >= 0 when the track feeds the mixer */

	SwrContext *swr = nullptr;
	int swr_rate = 0, swr_channels = 0;
	AVSampleFormat swr_fmt = AV_SAMPLE_FMT_NONE;
	std::vector<std::vector<float>> out;

	SwsContext *sws = nullptr;
	std::vector<uint8_t> sws_buf;

	~Decoder()
	{
		if (swr)
			swr_free(&swr);
		if (sws)
			sws_freeContext(sws);
		if (ctx)
			avcodec_free_context(&ctx);
	}
};

struct QueuedPacket {
	AVPacket *pkt;
	uint64_t release_ns;
};

std::string av_err(int code)
{
	char buf[AV_ERROR_MAX_STRING_SIZE] = {};
	av_strerror(code, buf, sizeof(buf));
	return buf;
}

class SrtInput {
public:
	SrtInput(obs_data_t *settings, obs_source_t *src) : source(src)
	{
		load(settings);
		start();
	}
	~SrtInput() { stop_thread(); }

	void update(obs_data_t *settings)
	{
		stop_thread();
		load(settings);
		start();
	}

	obs_source_t *source;

private:
	Config cfg;
	std::thread thread;
	std::atomic<bool> stop{false};

	void load(obs_data_t *s)
	{
		cfg.mode = (int)obs_data_get_int(s, S_MODE);
		cfg.host = obs_data_get_string(s, S_HOST);
		cfg.ipv6 = obs_data_get_bool(s, S_IPV6);
		cfg.latency_ms = (int)obs_data_get_int(s, S_LATENCY);
		cfg.port = (int)obs_data_get_int(s, S_PORT);
		cfg.decoder_delay_ms = (int)obs_data_get_int(s, S_DECODER_DELAY);
		cfg.stream_id = obs_data_get_string(s, S_STREAM_ID);
		cfg.passphrase = obs_data_get_string(s, S_PASSPHRASE);
		cfg.key_length = (int)obs_data_get_int(s, S_KEY_LENGTH);
		cfg.audio_track = (int)obs_data_get_int(s, S_AUDIO_TRACK);
	}

	void start()
	{
		stop = false;
		thread = std::thread([this] { run(); });
	}

	void stop_thread()
	{
		stop = true;
		if (thread.joinable())
			thread.join();
		obs_source_output_video(source, nullptr);
	}

	void sleep_interruptible(int ms)
	{
		for (int i = 0; i < ms / 20 && !stop; i++)
			std::this_thread::sleep_for(std::chrono::milliseconds(20));
	}

	void run()
	{
		while (!stop) {
			session();
			obs_source_output_video(source, nullptr);
			sleep_interruptible(1000);
		}
	}

	static int interrupt_cb(void *opaque) { return static_cast<std::atomic<bool> *>(opaque)->load() ? 1 : 0; }

	bool build_url(std::string &url, AVDictionary **opts)
	{
		static const char *const mode_names[] = {"caller", "listener", "rendezvous"};
		std::string host = cfg.host;

		if (cfg.mode == SRT_MODE_LISTENER) {
			host = cfg.ipv6 ? "[::]" : "0.0.0.0";
		} else {
			while (!host.empty() && host.front() == ' ')
				host.erase(host.begin());
			while (!host.empty() && host.back() == ' ')
				host.pop_back();
			if (host.empty()) {
				slog(LOG_ERROR, "host name is empty");
				return false;
			}
			if (host.find(':') != std::string::npos && host.front() != '[')
				host = "[" + host + "]";
		}
		if (cfg.port < 1 || cfg.port > 65535) {
			slog(LOG_ERROR, "invalid port %d", cfg.port);
			return false;
		}
		if (!cfg.passphrase.empty() && (cfg.passphrase.size() < 10 || cfg.passphrase.size() > 64)) {
			slog(LOG_ERROR, "passphrase must have between 10 and 64 characters");
			return false;
		}

		url = "srt://" + host + ":" + std::to_string(cfg.port);
		av_dict_set(opts, "mode", mode_names[cfg.mode], 0);
		av_dict_set_int(opts, "latency", (int64_t)cfg.latency_ms * 1000, 0);
		av_dict_set_int(opts, "timeout", 5000000, 0);
		if (cfg.mode == SRT_MODE_LISTENER && cfg.ipv6)
			av_dict_set(opts, "ipv6only", "0", 0);
		if (!cfg.stream_id.empty())
			av_dict_set(opts, "streamid", cfg.stream_id.c_str(), 0);
		if (!cfg.passphrase.empty()) {
			av_dict_set(opts, "passphrase", cfg.passphrase.c_str(), 0);
			av_dict_set_int(opts, "pbkeylen", cfg.key_length, 0);
		}
		return true;
	}

	Decoder *open_decoder(AVStream *st)
	{
		const AVCodec *codec = avcodec_find_decoder(st->codecpar->codec_id);
		if (!codec) {
			slog(LOG_WARNING, "no decoder for stream %d", st->index);
			return nullptr;
		}
		auto *d = new Decoder;
		d->ctx = avcodec_alloc_context3(codec);
		avcodec_parameters_to_context(d->ctx, st->codecpar);
		d->ctx->pkt_timebase = st->time_base;
		if (codec->type == AVMEDIA_TYPE_VIDEO) {
			d->ctx->flags |= AV_CODEC_FLAG_LOW_DELAY;
			d->ctx->thread_count = 0;
		}
		int r = avcodec_open2(d->ctx, codec, nullptr);
		if (r < 0) {
			slog(LOG_WARNING, "cannot open decoder %s: %s", codec->name, av_err(r).c_str());
			delete d;
			return nullptr;
		}
		d->stream = st;
		d->index = st->index;
		return d;
	}

	void session()
	{
		std::string url;
		AVDictionary *opts = nullptr;
		if (!build_url(url, &opts)) {
			av_dict_free(&opts);
			sleep_interruptible(3000);
			return;
		}

		AVFormatContext *fmt = avformat_alloc_context();
		fmt->interrupt_callback.callback = interrupt_cb;
		fmt->interrupt_callback.opaque = &stop;
		fmt->probesize = 2000000;
		fmt->max_analyze_duration = 1500000;

		slog(LOG_INFO, "opening %s (%s)", url.c_str(),
			 cfg.mode == SRT_MODE_CALLER ? "caller" : cfg.mode == SRT_MODE_LISTENER ? "listener" : "rendezvous");
		int r = avformat_open_input(&fmt, url.c_str(), nullptr, &opts);
		av_dict_free(&opts);
		if (r < 0) {
			if (!stop)
				slog(LOG_WARNING, "SRT connection failed: %s", av_err(r).c_str());
			return; /* avformat_open_input frees fmt on failure */
		}

		r = avformat_find_stream_info(fmt, nullptr);
		if (r < 0) {
			if (!stop)
				slog(LOG_WARNING, "cannot read stream info: %s", av_err(r).c_str());
			avformat_close_input(&fmt);
			return;
		}

		std::vector<Decoder *> decoders;
		std::vector<int> audio_streams;
		int video_idx = av_find_best_stream(fmt, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
		for (unsigned i = 0; i < fmt->nb_streams; i++)
			if (fmt->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO)
				audio_streams.push_back((int)i);

		std::vector<int> wanted;
		if (cfg.audio_track == 0)
			wanted = audio_streams;
		else if ((size_t)cfg.audio_track <= audio_streams.size())
			wanted.push_back(audio_streams[cfg.audio_track - 1]);
		else
			slog(LOG_WARNING, "audio track %d not present in the stream (%d audio tracks found)",
				 cfg.audio_track, (int)audio_streams.size());

		for (unsigned i = 0; i < fmt->nb_streams; i++)
			fmt->streams[i]->discard = AVDISCARD_ALL;

		if (video_idx >= 0) {
			fmt->streams[video_idx]->discard = AVDISCARD_DEFAULT;
			if (Decoder *d = open_decoder(fmt->streams[video_idx]))
				decoders.push_back(d);
		}
		int mix_count = 0;
		const bool mix = wanted.size() > 1;
		for (int idx : wanted) {
			fmt->streams[idx]->discard = AVDISCARD_DEFAULT;
			if (Decoder *d = open_decoder(fmt->streams[idx])) {
				if (mix)
					d->mix_slot = mix_count++;
				decoders.push_back(d);
			}
		}

		if (decoders.empty()) {
			slog(LOG_WARNING, "no decodable audio or video stream");
			avformat_close_input(&fmt);
			return;
		}
		slog(LOG_INFO, "connected: %d decoder(s), %d audio track(s) available", (int)decoders.size(),
			 (int)audio_streams.size());

		std::mutex m;
		std::deque<QueuedPacket> queue;
		std::atomic<bool> done{false};

		std::thread decode_thread([&] {
			AudioMixer mixer((size_t)(mix_count > 0 ? mix_count : 1));
			uint64_t video_count = 0;
			while (!stop) {
				QueuedPacket qp{};
				{
					std::lock_guard<std::mutex> lk(m);
					if (!queue.empty())
						qp = queue.front();
				}
				if (!qp.pkt) {
					if (done)
						break;
					std::this_thread::sleep_for(std::chrono::milliseconds(2));
					continue;
				}
				uint64_t now = os_gettime_ns();
				if (qp.release_ns > now) {
					uint64_t wait_ms = (qp.release_ns - now) / 1000000;
					std::this_thread::sleep_for(std::chrono::milliseconds(wait_ms > 5 ? 5 : (wait_ms ? wait_ms : 1)));
					continue;
				}
				{
					std::lock_guard<std::mutex> lk(m);
					queue.pop_front();
				}
				for (Decoder *d : decoders) {
					if (d->index == qp.pkt->stream_index) {
						decode(*d, qp.pkt, mixer, video_count);
						break;
					}
				}
				av_packet_free(&qp.pkt);
			}
		});

		const uint64_t delay_ns = (uint64_t)cfg.decoder_delay_ms * 1000000ULL;
		while (!stop) {
			AVPacket *pkt = av_packet_alloc();
			r = av_read_frame(fmt, pkt);
			if (r < 0) {
				av_packet_free(&pkt);
				if (!stop)
					slog(LOG_WARNING, "stream ended: %s", av_err(r).c_str());
				break;
			}
			bool keep = false;
			for (Decoder *d : decoders)
				if (d->index == pkt->stream_index)
					keep = true;
			if (!keep) {
				av_packet_free(&pkt);
				continue;
			}
			std::lock_guard<std::mutex> lk(m);
			queue.push_back({pkt, os_gettime_ns() + delay_ns});
		}

		done = true;
		decode_thread.join();
		for (auto &qp : queue)
			av_packet_free(&qp.pkt);
		for (Decoder *d : decoders)
			delete d;
		avformat_close_input(&fmt);
		slog(LOG_INFO, "disconnected");
	}

	static uint64_t to_ns(const AVFrame *f, const Decoder &d, uint64_t &last)
	{
		int64_t pts = f->best_effort_timestamp;
		if (pts == AV_NOPTS_VALUE)
			return last;
		int64_t ns = av_rescale_q(pts, d.stream->time_base, AVRational{1, 1000000000});
		last = (uint64_t)ns;
		return last;
	}

	uint64_t last_video_ts = 0;
	uint64_t last_audio_ts = 0;

	void decode(Decoder &d, AVPacket *pkt, AudioMixer &mixer, uint64_t &video_count)
	{
		if (avcodec_send_packet(d.ctx, pkt) < 0)
			return;
		AVFrame *f = av_frame_alloc();
		while (avcodec_receive_frame(d.ctx, f) >= 0) {
			if (d.ctx->codec_type == AVMEDIA_TYPE_VIDEO) {
				emit_video(d, f);
				video_count++;
			} else if (d.ctx->codec_type == AVMEDIA_TYPE_AUDIO) {
				emit_audio(d, f, mixer);
			}
			av_frame_unref(f);
		}
		av_frame_free(&f);
	}

	void emit_video(Decoder &d, AVFrame *f)
	{
		obs_source_frame2 out = {};
		AVPixelFormat pf = (AVPixelFormat)f->format;
		uint8_t *data[4] = {f->data[0], f->data[1], f->data[2], f->data[3]};
		int linesize[4] = {f->linesize[0], f->linesize[1], f->linesize[2], f->linesize[3]};
		video_format vf = VIDEO_FORMAT_NONE;
		bool full = f->color_range == AVCOL_RANGE_JPEG;

		switch (pf) {
		case AV_PIX_FMT_YUVJ420P:
			full = true;
			[[fallthrough]];
		case AV_PIX_FMT_YUV420P:
			vf = VIDEO_FORMAT_I420;
			break;
		case AV_PIX_FMT_NV12:
			vf = VIDEO_FORMAT_NV12;
			break;
		case AV_PIX_FMT_YUVJ422P:
			full = true;
			[[fallthrough]];
		case AV_PIX_FMT_YUV422P:
			vf = VIDEO_FORMAT_I422;
			break;
		case AV_PIX_FMT_YUVJ444P:
			full = true;
			[[fallthrough]];
		case AV_PIX_FMT_YUV444P:
			vf = VIDEO_FORMAT_I444;
			break;
		case AV_PIX_FMT_YUV420P10LE:
			vf = VIDEO_FORMAT_I010;
			break;
		case AV_PIX_FMT_P010LE:
			vf = VIDEO_FORMAT_P010;
			break;
		case AV_PIX_FMT_YUV422P10LE:
			vf = VIDEO_FORMAT_I210;
			break;
		default: {
			/* anything else is converted to 8-bit NV12 */
			d.sws = sws_getCachedContext(d.sws, f->width, f->height, pf, f->width, f->height, AV_PIX_FMT_NV12,
							 SWS_BILINEAR, nullptr, nullptr, nullptr);
			if (!d.sws)
				return;
			int sz = av_image_get_buffer_size(AV_PIX_FMT_NV12, f->width, f->height, 32);
			d.sws_buf.resize((size_t)sz);
			uint8_t *dst[4] = {};
			int dst_ls[4] = {};
			av_image_fill_arrays(dst, dst_ls, d.sws_buf.data(), AV_PIX_FMT_NV12, f->width, f->height, 32);
			sws_scale(d.sws, f->data, f->linesize, 0, f->height, dst, dst_ls);
			for (int i = 0; i < 4; i++) {
				data[i] = dst[i];
				linesize[i] = dst_ls[i];
			}
			vf = VIDEO_FORMAT_NV12;
			break;
		}
		}

		video_colorspace cs;
		out.trc = VIDEO_TRC_DEFAULT;
		if (f->color_trc == AVCOL_TRC_SMPTE2084) {
			cs = VIDEO_CS_2100_PQ;
			out.trc = VIDEO_TRC_PQ;
		} else if (f->color_trc == AVCOL_TRC_ARIB_STD_B67) {
			cs = VIDEO_CS_2100_HLG;
			out.trc = VIDEO_TRC_HLG;
		} else if (f->colorspace == AVCOL_SPC_BT709) {
			cs = VIDEO_CS_709;
		} else if (f->colorspace == AVCOL_SPC_BT470BG || f->colorspace == AVCOL_SPC_SMPTE170M) {
			cs = VIDEO_CS_601;
		} else {
			cs = f->height >= 720 ? VIDEO_CS_709 : VIDEO_CS_601;
		}
		video_range_type range = full ? VIDEO_RANGE_FULL : VIDEO_RANGE_PARTIAL;
		if (!video_format_get_parameters_for_format(cs, range, vf, out.color_matrix, out.color_range_min,
								out.color_range_max))
			return;

		for (int i = 0; i < 4; i++) {
			out.data[i] = data[i];
			out.linesize[i] = (uint32_t)linesize[i];
		}
		out.width = (uint32_t)f->width;
		out.height = (uint32_t)f->height;
		out.format = vf;
		out.range = range;
		out.timestamp = to_ns(f, d, last_video_ts);
		obs_source_output_video2(source, &out);
	}

	static obs_source_audio make_audio(const uint8_t *const *planes, size_t channels, uint32_t frames,
					   speaker_layout spk, int rate, uint64_t ts)
	{
		obs_source_audio a = {};
		for (size_t i = 0; i < channels && i < MAX_AV_PLANES; i++)
			a.data[i] = planes[i];
		a.frames = frames;
		a.speakers = spk;
		a.format = AUDIO_FORMAT_FLOAT_PLANAR;
		a.samples_per_sec = (uint32_t)rate;
		a.timestamp = ts;
		return a;
	}

	static speaker_layout layout_for(int ch)
	{
		switch (ch) {
		case 1:
			return SPEAKERS_MONO;
		case 4:
			return SPEAKERS_4POINT0;
		case 6:
			return SPEAKERS_5POINT1;
		case 8:
			return SPEAKERS_7POINT1;
		default:
			return SPEAKERS_STEREO;
		}
	}

	void emit_audio(Decoder &d, AVFrame *f, AudioMixer &mixer)
	{
		const bool mixing = d.mix_slot >= 0;
		int in_ch = f->ch_layout.nb_channels;
		int out_ch = mixing ? 2 : ((in_ch == 1 || in_ch == 2 || in_ch == 4 || in_ch == 6 || in_ch == 8) ? in_ch : 2);
		int out_rate = mixing ? kMixRate : f->sample_rate;

		if (!d.swr || d.swr_rate != f->sample_rate || d.swr_channels != in_ch || d.swr_fmt != f->format) {
			if (d.swr)
				swr_free(&d.swr);
			AVChannelLayout out_layout;
			av_channel_layout_default(&out_layout, out_ch);
			int r = swr_alloc_set_opts2(&d.swr, &out_layout, AV_SAMPLE_FMT_FLTP, out_rate, &f->ch_layout,
							(AVSampleFormat)f->format, f->sample_rate, 0, nullptr);
			if (r < 0 || swr_init(d.swr) < 0) {
				slog(LOG_WARNING, "audio resampler init failed");
				if (d.swr)
					swr_free(&d.swr);
				return;
			}
			d.swr_rate = f->sample_rate;
			d.swr_channels = in_ch;
			d.swr_fmt = (AVSampleFormat)f->format;
		}

		int cap = (int)av_rescale_rnd(swr_get_delay(d.swr, f->sample_rate) + f->nb_samples, out_rate,
						  f->sample_rate, AV_ROUND_UP);
		d.out.resize((size_t)out_ch);
		uint8_t *ptrs[MAX_AV_PLANES] = {};
		for (int c = 0; c < out_ch; c++) {
			d.out[(size_t)c].resize((size_t)cap);
			ptrs[c] = reinterpret_cast<uint8_t *>(d.out[(size_t)c].data());
		}
		int n = swr_convert(d.swr, ptrs, cap, (const uint8_t **)f->extended_data, f->nb_samples);
		if (n <= 0)
			return;

		uint64_t ts = to_ns(f, d, last_audio_ts);
		last_audio_ts = ts + (uint64_t)n * 1000000000ULL / (uint64_t)out_rate;

		if (mixing) {
			mixer.push((size_t)d.mix_slot, d.out[0].data(), d.out[1].data(), (size_t)n, ts);
			mixer.drain([&](const float *l, const float *r, size_t cnt, uint64_t mts) {
				const uint8_t *planes[2] = {reinterpret_cast<const uint8_t *>(l),
								reinterpret_cast<const uint8_t *>(r)};
				obs_source_audio a = make_audio(planes, 2, (uint32_t)cnt, SPEAKERS_STEREO, kMixRate, mts);
				obs_source_output_audio(source, &a);
			});
		} else {
			obs_source_audio a = make_audio(ptrs, (size_t)out_ch, (uint32_t)n, layout_for(out_ch), out_rate, ts);
			obs_source_output_audio(source, &a);
		}
	}
};

/* ---- obs_source_info callbacks ---- */

const char *get_name(void *)
{
	return obs_module_text("SrtInput.Name");
}

void *create(obs_data_t *settings, obs_source_t *source)
{
	return new SrtInput(settings, source);
}

void destroy(void *data)
{
	delete static_cast<SrtInput *>(data);
}

void update(void *data, obs_data_t *settings)
{
	static_cast<SrtInput *>(data)->update(settings);
}

void get_defaults(obs_data_t *s)
{
	obs_data_set_default_int(s, S_MODE, SRT_MODE_CALLER);
	obs_data_set_default_string(s, S_HOST, "");
	obs_data_set_default_bool(s, S_IPV6, false);
	obs_data_set_default_int(s, S_LATENCY, 120);
	obs_data_set_default_int(s, S_PORT, 9000);
	obs_data_set_default_int(s, S_DECODER_DELAY, 0);
	obs_data_set_default_string(s, S_STREAM_ID, "");
	obs_data_set_default_string(s, S_PASSPHRASE, "");
	obs_data_set_default_int(s, S_KEY_LENGTH, 16);
	obs_data_set_default_int(s, S_AUDIO_TRACK, 0);
}

/* Shows only the options that apply to the selected SRT type. */
bool mode_modified(obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	const long long mode = obs_data_get_int(settings, S_MODE);
	obs_property_set_visible(obs_properties_get(props, S_HOST), mode != SRT_MODE_LISTENER);
	obs_property_set_visible(obs_properties_get(props, S_IPV6), mode == SRT_MODE_LISTENER);
	return true;
}

obs_properties_t *get_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	obs_property_t *p = obs_properties_add_list(props, S_MODE, obs_module_text("SrtInput.Mode"),
							OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(p, obs_module_text("SrtInput.Mode.Caller"), SRT_MODE_CALLER);
	obs_property_list_add_int(p, obs_module_text("SrtInput.Mode.Listener"), SRT_MODE_LISTENER);
	obs_property_list_add_int(p, obs_module_text("SrtInput.Mode.Rendezvous"), SRT_MODE_RENDEZVOUS);
	obs_property_set_modified_callback(p, mode_modified);

	obs_properties_add_text(props, S_HOST, obs_module_text("SrtInput.Host"), OBS_TEXT_DEFAULT);
	obs_properties_add_bool(props, S_IPV6, obs_module_text("SrtInput.IPv6"));
	obs_properties_add_int(props, S_LATENCY, obs_module_text("SrtInput.Latency"), 0, 60000, 10);
	obs_properties_add_int(props, S_PORT, obs_module_text("SrtInput.Port"), 1, 65535, 1);
	obs_properties_add_int(props, S_DECODER_DELAY, obs_module_text("SrtInput.DecoderDelay"), 0, 10000, 10);
	obs_properties_add_text(props, S_STREAM_ID, obs_module_text("SrtInput.StreamId"), OBS_TEXT_DEFAULT);
	obs_properties_add_text(props, S_PASSPHRASE, obs_module_text("SrtInput.Passphrase"), OBS_TEXT_PASSWORD);

	p = obs_properties_add_list(props, S_KEY_LENGTH, obs_module_text("SrtInput.KeyLength"), OBS_COMBO_TYPE_LIST,
					OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(p, "32", 32);
	obs_property_list_add_int(p, "24", 24);
	obs_property_list_add_int(p, "16", 16);

	p = obs_properties_add_list(props, S_AUDIO_TRACK, obs_module_text("SrtInput.AudioTrack"), OBS_COMBO_TYPE_LIST,
					OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(p, obs_module_text("SrtInput.AudioTrack.All"), 0);
	for (int i = 1; i <= 8; i++) {
		char label[32];
		snprintf(label, sizeof(label), "Track %d", i);
		obs_property_list_add_int(p, label, i);
	}

	if (data) {
		obs_data_t *settings = obs_source_get_settings(static_cast<SrtInput *>(data)->source);
		mode_modified(props, nullptr, settings);
		obs_data_release(settings);
	}
	return props;
}

} // namespace

struct obs_source_info srt_input_source_info = []() {
	obs_source_info i = {};
	i.id = SRT_SOURCE_ID;
	i.type = OBS_SOURCE_TYPE_INPUT;
	i.output_flags = OBS_SOURCE_ASYNC_VIDEO | OBS_SOURCE_AUDIO;
	i.icon_type = OBS_ICON_TYPE_MEDIA;
	i.get_name = get_name;
	i.create = create;
	i.destroy = destroy;
	i.update = update;
	i.get_defaults = get_defaults;
	i.get_properties = get_properties;
	return i;
}();
