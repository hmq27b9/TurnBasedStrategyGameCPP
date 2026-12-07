//app/SceneStack.hpp
#pragma once
#include "app/Scene.hpp"
#include <memory>
#include <vector>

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
