#include "shared/plugin.hpp"

#include "plate.hpp"
void registerAudio(rack::Plugin* plugin) {
#ifdef SC_COMBINED
    constexpr const char* plateSlug = "AudioPlate";
#else
    constexpr const char* plateSlug = "Plate";
#endif
    pluginInstance = plugin;
    registerDrift(plugin);
    registerFilterCult(plugin);
    plugin->addModel(rack::createModel<audioPlates::Plate, audioPlates::Panel>(plateSlug));
}

#ifndef SC_COMBINED
#ifdef _WIN32
__declspec(dllexport)
#endif
void init(rack::Plugin* plugin) {
    registerAudio(plugin);
}
#endif
