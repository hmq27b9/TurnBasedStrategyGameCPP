//ui/Display.hpp
#pragma once
#include "raylib.h"
#include "core/World.hpp"
#include <string>
#include <vector>

class ScreenScaler {
public:
    static constexpr int SS = 2;   // supersample factor for text/shapes

    ScreenScaler(int baseW, int baseH);
    ~ScreenScaler();

    ScreenScaler(const ScreenScaler&)            = delete;
    ScreenScaler& operator=(const ScreenScaler&) = delete;

    void beginVirtual();
    void endVirtual();

    int baseWidth()  const { return baseW_; }
    int baseHeight() const { return baseH_; }

private:
    int baseW_, baseH_;
    RenderTexture2D target_;
};

// Draw text at a LOGICAL font size and LOGICAL position, but rasterized at
// SS times the density so it stays sharp when the frame is scaled up.
void DrawTextHi(const char* text, int x, int y, int sz, Color c);
void DrawTextHi(const char* text, float x, float y, float sz, Color c);

Vector2 realToVirtual(Vector2 realPos, int baseW, int baseH);

// ALL map<->screen coordinate maths, including the view rotation
// (0..3 = 0/90/180/270 degrees clockwise). No drawing happens here.
// Everything else (renderers, zones, mouse picking, cursor movement) must go
// through tilePos(), tileFromPoint() and stepOnScreen() so it stays correct
// when rotated.
class Viewport {
public:
    // Tells the viewport the map size and the area (logical coords) it may
    // use; tile size is chosen to fit, and the map is centred in the area.
    void setMap(int mapW, int mapH, int areaX, int areaY, int areaW, int areaH);
    void setRotation(int quarterTurns);
    int  rotation() const { return rot_; }

    int tileSize() const { return ts_; }
    int originX()  const { return ox_; }
    int originY()  const { return oy_; }

    Vector2   tilePos(int gx, int gy) const;                      // top-left pixel
    Rectangle tileRect(int gx, int gy) const;
    Rectangle regionRect(int x0, int y0, int x1, int y1) const;   // bounding rect on screen
    bool tileFromPoint(float px, float py, int& gx, int& gy) const; // false if off-map
    // Moves (gx,gy) one step in SCREEN space (dsx/dsy in -1..1). False if it
    // would leave the map.
    bool stepOnScreen(int& gx, int& gy, int dsx, int dsy) const;

private:
    void refit();
    void toScreenCell(int gx, int gy, int& sx, int& sy) const;
    void fromScreenCell(int sx, int sy, int& gx, int& gy) const;
    int  screenCols() const { return (rot_ & 1) ? mapH_ : mapW_; }
    int  screenRows() const { return (rot_ & 1) ? mapW_ : mapH_; }

    int ts_ = 56, ox_ = 40, oy_ = 60;
    int mapW_ = 0, mapH_ = 0, rot_ = 0;
    int ax_ = 0, ay_ = 0, aw_ = 0, ah_ = 0;
};

// Look-and-layout facts shared by more than one renderer.
namespace theme {

inline constexpr int SIDEBAR_X = 840;   // battle HUD and setup panels

const char* terrainName(Terrain t);
const char* terrainBlurb(Terrain t);
Color       terrainColor(Terrain t);

// Modifiers are stored as percentages around 100; these give the shown delta.
inline int atkBonus(int attackMod)  { return attackMod - 100; }
inline int defBonus(int defenseMod) { return 100 - defenseMod; }
inline int moveBonus(const Tile& t)  { return terrainMoveBonus(t.terrain) + 1 - t.moveCost; }   // vs open ground

} // namespace theme

// Filled rectangle + gold/sky outline + centred label. The caller decides
// the rectangle (so a hover "grow" is just a bigger rect).
void drawButton(Rectangle r, const char* label, bool hovered, int fontSize = 20);

// One row: a label, optional value cells, optional ">" chevron.
struct MenuItem {
    std::string label;
    std::vector<std::string> cells;   // value columns (see MenuStyle::cellX)
    Color valueColor = LIGHTGRAY;
    bool chevron = false;             // draws ">" at the right edge
    bool danger  = false;             // orange highlight instead of yellow
};

// Layout knobs. All offsets are relative to the (x, w) passed to Menu::draw.
struct MenuStyle {
    int rowStep       = 48;
    int highlightH    = 30;
    int highlightDy   = 4;     // highlight starts this far above the text
    int highlightInset = 12;   // highlight is x+inset .. x+w-inset
    int fontSize      = 18;
    int labelX        = 24;
    int cellFontSize  = 18;
    std::vector<int> cellX = { 260 };
    int chevronX      = -36;   // from the right edge (x + w)
    bool boxCells     = false; // outline the active cell of the selected row
};

// Highlighted-row list. Replaces the hand-rolled row drawing that
// configView / setupView each had. Selection state lives here; the owning
// scene fills `items` from its own data.
struct Menu {
    std::vector<MenuItem> items;
    int  selected   = 0;
    int  activeCell = 0;       // boxCells only
    bool capturing  = false;   // boxCells only: shows "press key"

    int  count() const { return (int)items.size(); }
    void move(int delta);      // wraps around
    int  height(const MenuStyle& s) const { return count() * s.rowStep; }
    void draw(int x, int y, int w, const MenuStyle& s) const;
};

struct PanelOrigin { int x, y; };

// Dims the whole frame, draws a centred w*h panel with a gold outline and
// the title at its top-left. Returns the panel's top-left corner.
PanelOrigin drawPanel(int baseW, int baseH, int w, int h, const char* title);
