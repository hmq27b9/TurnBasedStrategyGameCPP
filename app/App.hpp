//app/App.hpp
#pragma once
#include "app/Config.hpp"
#include <vector>
#include <memory>
#include "core/Battle.hpp"
#include "core/World.hpp"
#include "ui/Display.hpp"

struct AppContext;

// One screen of the game. Scenes never touch each other directly; they ask
// the SceneStack (via AppContext::scenes) to push / pop / replace.
class Scene {
public:
    virtual ~Scene() = default;

    virtual void update(AppContext& ctx, const std::vector<Intent>& intents) = 0;
    // onTop == false when an overlay is open above this scene (so e.g. hover
    // previews and button hover states can be suppressed).
    virtual void draw(AppContext& ctx, bool onTop) = 0;

    // An overlay is drawn on top of the scene beneath it (which still draws).
    virtual bool isOverlay() const { return false; }
};

// Only the top scene receives update(). push/pop/replace are DEFERRED until
// the running update() returns, so a scene can safely replace itself.
class SceneStack {
public:
    void push(std::unique_ptr<Scene> s);
    void pop();
    void replace(std::unique_ptr<Scene> s);   // pop top, push s

    void update(AppContext& ctx, const std::vector<Intent>& intents);
    void draw(AppContext& ctx);

    void flush();                              // apply queued operations now
    bool empty() const { return stack_.empty(); }

private:
    enum class OpType { Push, Pop, Replace };
    struct Op { OpType type; std::unique_ptr<Scene> scene; };

    std::vector<std::unique_ptr<Scene>> stack_;
    std::vector<Op> pending_;
};

class SceneStack;

// Everything scenes share. Created after InitWindow().
struct AppContext {
    explicit AppContext(const MapData& terrainMap);

    // ---- app-wide ----
    ScreenSettings settings;
    KeyBindings    keys;
    ScreenScaler   scaler{ 1280, 720 };
    Viewport       viewport;      // map<->screen maths; rotation is a global setting
    SceneStack*    scenes = nullptr;
    bool           quit = false;

    // ---- current skirmish (shared by Setup -> Deploy -> Battle) ----
    MapData     terrain;          // terrain only
    SetupConfig setup;
    std::shared_ptr<Battle> battle;

    void rebuildBattle();         // new Battle from `setup`, armies auto-placed

    // ---- settings actions (each persists settings.json) ----
    void rotateView(int quarterTurns);
    void toggleFullscreen();
    void applyWindowSettings();   // resolution + fullscreen from `settings`
    void persistSettings();

    // Mouse position in logical (1280x720) coordinates.
    Vector2 pointer() const;
};

// Grid cursor in MAP coordinates; movement is screen-relative so it stays
// intuitive under view rotation. Shared by the deploy and battle scenes.
struct Cursor {
    int gx = -1, gy = -1;

    bool valid() const { return gx >= 0 && gy >= 0; }
    // If out of bounds: first living player unit, else map centre.
    void ensureInBounds(const Battle& b);
    void move(const Viewport& vp, const Battle& b, int screenDx, int screenDy);
    // Snaps to the tile under the pointer; false if the pointer is off-map.
    bool trackPointer(const Viewport& vp, float px, float py);
};

// Owns the shared context and the scene stack, and runs the frame loop.
// Must be constructed after InitWindow() and destroyed before CloseWindow().
class App {
public:
    explicit App(const MapData& terrainMap);

    App(const App&)            = delete;
    App& operator=(const App&) = delete;

    void run();

private:
    AppContext ctx_;
    SceneStack scenes_;
};
