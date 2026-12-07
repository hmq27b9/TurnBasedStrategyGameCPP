//ui/SettingsRenderer.hpp
#pragma once
#include "ui/widgets/Menu.hpp"

// The three settings screens. The scene fills the Menu; this only lays out.
class SettingsRenderer {
public:
    void drawMain      (const Menu& m, int baseW, int baseH) const;
    void drawResolution(const Menu& m, int baseW, int baseH) const;
    // Row == m.count()-1 is expected to be the "Reset to defaults" row.
    void drawControls  (const Menu& m, int baseW, int baseH) const;
};
