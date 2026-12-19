#pragma once
#include <sc/plate.hpp>

namespace plates {

using Plate = sc::PlateModule;

struct Panel : sc::ui::PlateWidget {
    explicit Panel(Plate* m) : sc::ui::PlateWidget(m, makeConfig()) {}

    static sc::ui::PlateConfig makeConfig() {
        sc::ui::PlateConfig cfg;
        cfg.plugin = pluginInstance;
        cfg.product = sc::ProductId::Audio;
        cfg.hp = 4;
        cfg.showVerticalTitle = true;
        cfg.previewFallback = "FELT PIANO";
        cfg.defaultDarkAccentHex = 0x007062;
        cfg.defaultLightAccentHex = 0x20e6c1;
        return cfg;
    }
};

} // namespace plates
