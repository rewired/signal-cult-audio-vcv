#pragma once
#include <rack.hpp>

inline rack::Plugin* pluginInstance = nullptr;
void registerDrift(rack::Plugin*);
void registerFilterCult(rack::Plugin*);
