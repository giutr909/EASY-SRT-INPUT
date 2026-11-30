// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <obs-module.h>

#ifndef PLUGIN_VERSION
#define PLUGIN_VERSION "0.0.0"
#endif

#define SRT_SOURCE_ID "srt_input"

#define S_MODE "srt_mode"
#define S_HOST "host"
#define S_IPV6 "ipv6"
#define S_LATENCY "latency"
#define S_PORT "port"
#define S_DECODER_DELAY "decoder_delay"
#define S_STREAM_ID "stream_id"
#define S_PASSPHRASE "passphrase"
#define S_KEY_LENGTH "key_length"
#define S_AUDIO_TRACK "audio_track"

enum srt_mode { SRT_MODE_CALLER = 0, SRT_MODE_LISTENER = 1, SRT_MODE_RENDEZVOUS = 2 };

extern struct obs_source_info srt_input_source_info;
