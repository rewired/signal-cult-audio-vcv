#include "shared/plugin.hpp"

void init(rack::Plugin* plugin) {
    pluginInstance = plugin;
    registerDrift(plugin);
    registerFilterCult(plugin);
}
