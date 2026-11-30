// SPDX-License-Identifier: GPL-2.0-or-later
#include <obs-module.h>

#include "srt-source.hpp"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("easy-srt-input", "en-US")

MODULE_EXPORT const char *obs_module_description(void)
{
	return "Easy SRT Input source (caller, listener and rendezvous)";
}

bool obs_module_load(void)
{
	obs_register_source(&srt_input_source_info);
	blog(LOG_INFO, "[easy-srt-input] loaded (version %s)", PLUGIN_VERSION);
	return true;
}
