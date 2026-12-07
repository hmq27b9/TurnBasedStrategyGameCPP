//app/scenes/SettingsScene.hpp
#pragma once
#include "app/Scene.hpp"
#include "ui/SettingsRenderer.hpp"
#include "ui/widgets/Menu.hpp"
#include <functional>
#include <string>

// Overlay pushed on top of Setup / Deploy / Battle. Everything it changes is
// applied (and saved) immediately, so there is no separate "preview" copy.
class SettingsScene : public Scene {
public:
    using ContextAction = std::function<void(AppContext&)>;

    // The 5th row is context-sensitive: `contextLabel` is its text and
    // `contextAction` (may be null) runs after the overlay closes.
    SettingsScene(std::string contextLabel, ContextAction contextAction);

    void update(AppContext& ctx, const std::vector<Intent>& intents) override;
    void draw(AppContext& ctx, bool onTop) override;
    bool isOverlay() const override { return true; }

private:
    enum class Mode { Main, Resolution, Controls };
    enum Item { Resolution = 0, Fullscreen, ViewAngle, Controls, ContextRow, Quit, ItemCount };

    void buildMain(const AppContext& ctx);
    void buildResolution(const AppContext& ctx);
    void buildControls(const AppContext& ctx);

    void updateMain(AppContext& ctx, const std::vector<Intent>& intents);
    void updateResolution(AppContext& ctx, const std::vector<Intent>& intents);
    void updateControls(AppContext& ctx, const std::vector<Intent>& intents);

    Mode mode_ = Mode::Main;
    std::string contextLabel_;
    ContextAction contextAction_;

    Menu main_, resolution_, controls_;
    bool capturing_ = false;   // controls: waiting for the new key

    SettingsRenderer renderer_;
};
