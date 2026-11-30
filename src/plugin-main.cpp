// SPDX-License-Identifier: GPL-2.0-or-later
#include <obs-module.h>

#include "srt-source.hpp"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("obs-input-srt", "en-US")

MODULE_EXPORT const char *obs_module_description(void)
{
	return "SRT input source (caller, listener and rendezvous)";
}

bool obs_module_load(void)
{
	obs_register_source(&srt_input_source_info);
	blog(LOG_INFO, "[obs-input-srt] loaded (version %s)", PLUGIN_VERSION);
	return true;
}
