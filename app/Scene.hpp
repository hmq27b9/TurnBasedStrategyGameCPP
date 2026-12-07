//app/Scene.hpp
#pragma once
#include "app/Input.hpp"
#include <vector>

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
