#include "shared/plugin.hpp"

#include "plate.hpp"
void init(rack::Plugin* plugin) {
    pluginInstance = plugin;
    registerDrift(plugin);
    registerFilterCult(plugin);
    plugin->addModel(rack::createModel<plates::Plate, plates::Panel>("Plate"));
}
