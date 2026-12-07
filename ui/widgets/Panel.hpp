//ui/widgets/Panel.hpp
#pragma once

struct PanelOrigin { int x, y; };

// Dims the whole frame, draws a centred w*h panel with a gold outline and
// the title at its top-left. Returns the panel's top-left corner.
PanelOrigin drawPanel(int baseW, int baseH, int w, int h, const char* title);
