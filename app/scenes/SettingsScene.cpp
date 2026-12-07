//app/scenes/SettingsScene.cpp
#include "app/scenes/SettingsScene.hpp"
#include "app/AppContext.hpp"
#include "app/SceneStack.hpp"
#include <algorithm>
#include <utility>

SettingsScene::SettingsScene(std::string contextLabel, ContextAction contextAction)
    : contextLabel_(std::move(contextLabel)), contextAction_(std::move(contextAction)) {}

// ---- menu contents ----

void SettingsScene::buildMain(const AppContext& ctx) {
    const auto& presets = resolutionPresets();
    const int idx = std::clamp(ctx.settings.presetIndex, 0, (int)presets.size() - 1);

    MenuItem res;  res.label = "Resolution";
    res.cells = { std::to_string(presets[idx].w) + " x " + std::to_string(presets[idx].h) };
    res.chevron = true;

    MenuItem fs;   fs.label = "Fullscreen";
    fs.cells = { ctx.settings.fullscreen ? "ON" : "OFF" };
    fs.valueColor = ctx.settings.fullscreen ? ORANGE : SKYBLUE;

    MenuItem view; view.label = "View angle";
    view.cells = { std::to_string((((ctx.settings.viewRotation % 4) + 4) % 4) * 90) + " deg" };

    MenuItem ctl;  ctl.label = "Controls";
    ctl.chevron = true;

    MenuItem ctxRow; ctxRow.label = contextLabel_;

    MenuItem quit; quit.label = "Quit Game"; quit.danger = true;

    main_.items = { res, fs, view, ctl, ctxRow, quit };
}

void SettingsScene::buildResolution(const AppContext& ctx) {
    const auto& presets = resolutionPresets();
    resolution_.items.clear();
    for (int i = 0; i < (int)presets.size(); ++i) {
        MenuItem it;
        it.label = std::to_string(presets[i].w) + " x " + std::to_string(presets[i].h);
        it.cells = { i == ctx.settings.presetIndex ? "(current)" : "" };
        it.valueColor = SKYBLUE;
        resolution_.items.push_back(std::move(it));
    }
}

void SettingsScene::buildControls(const AppContext& ctx) {
    controls_.items.clear();
    for (int i = 0; i < (int)Action::Count; ++i) {
        MenuItem it;
        it.label = KeyBindings::actionLabel((Action)i);
        for (int s = 0; s < KeyBindings::SLOTS; ++s)
            it.cells.push_back(KeyBindings::keyName(ctx.keys.get((Action)i, s)));
        controls_.items.push_back(std::move(it));
    }
    MenuItem reset; reset.label = "Reset to defaults"; reset.danger = true;
    controls_.items.push_back(std::move(reset));
    controls_.capturing = capturing_;
}

// ---- input ----

void SettingsScene::updateMain(AppContext& ctx, const std::vector<Intent>& intents) {
    buildMain(ctx);
    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::MenuUp:   main_.move(-1); break;
            case IntentType::MenuDown: main_.move(+1); break;

            case IntentType::MenuConfirm:
                switch (main_.selected) {
                    case Item::Resolution:
                        mode_ = Mode::Resolution;
                        buildResolution(ctx);
                        resolution_.selected =
                            std::clamp(ctx.settings.presetIndex, 0, resolution_.count() - 1);
                        break;
                    case Item::Fullscreen:
                        // Toggle only here: no left/right path, so the value
                        // can't flip twice in one frame.
                        ctx.settings.fullscreen = !ctx.settings.fullscreen;
                        ctx.applyWindowSettings();
                        break;
                    case Item::ViewAngle:
                        ctx.rotateView(1);   // global setting: saved, applies to every map
                        break;
                    case Item::Controls:
                        mode_ = Mode::Controls;
                        controls_.selected = 0;
                        controls_.activeCell = 0;
                        capturing_ = false;
                        break;
                    case Item::ContextRow:
                        if (contextAction_) {
                            ctx.scenes->pop();
                            contextAction_(ctx);
                        }
                        break;
                    case Item::Quit:
                        ctx.quit = true;
                        ctx.scenes->pop();
                        break;
                    default: break;
                }
                return;

            case IntentType::MenuBack:
                ctx.scenes->pop();
                return;
            default: break;
        }
    }
}

void SettingsScene::updateResolution(AppContext& ctx, const std::vector<Intent>& intents) {
    buildResolution(ctx);
    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::MenuUp:   resolution_.move(-1); break;
            case IntentType::MenuDown: resolution_.move(+1); break;
            case IntentType::MenuConfirm:
                ctx.settings.presetIndex = resolution_.selected;
                ctx.applyWindowSettings();
                mode_ = Mode::Main;
                return;
            case IntentType::MenuBack:
                mode_ = Mode::Main;
                return;
            default: break;
        }
    }
}

void SettingsScene::updateControls(AppContext& ctx, const std::vector<Intent>& intents) {
    buildControls(ctx);
    const int n = (int)Action::Count;   // controls_.selected == n is the reset row

    // Waiting for the new key. ESC cancels; anything else is bound.
    if (capturing_) {
        for (const Intent& in : intents)
            if (in.type == IntentType::MenuBack) { capturing_ = false; return; }
        int k = input::pressedKey();
        if (k != 0) {
            ctx.keys.set((Action)controls_.selected, controls_.activeCell, k);
            capturing_ = false;
            ctx.persistSettings();
        }
        return;
    }

    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::MenuUp:   controls_.move(-1); break;
            case IntentType::MenuDown: controls_.move(+1); break;
            case IntentType::MenuLeft:
            case IntentType::MenuRight:
                controls_.activeCell = (controls_.activeCell + 1) % KeyBindings::SLOTS;
                break;

            case IntentType::MenuConfirm:
                if (controls_.selected == n) {
                    ctx.keys.resetDefaults();
                    ctx.persistSettings();
                } else {
                    capturing_ = true;
                }
                return;

            case IntentType::MenuDelete:
                if (controls_.selected < n) {
                    ctx.keys.clear((Action)controls_.selected, controls_.activeCell);
                    ctx.persistSettings();
                }
                break;

            case IntentType::MenuBack:
                mode_ = Mode::Main;
                return;
            default: break;
        }
    }
}

void SettingsScene::update(AppContext& ctx, const std::vector<Intent>& intents) {
    switch (mode_) {
        case Mode::Main:       updateMain(ctx, intents);       break;
        case Mode::Resolution: updateResolution(ctx, intents); break;
        case Mode::Controls:   updateControls(ctx, intents);   break;
    }
}

void SettingsScene::draw(AppContext& ctx, bool) {
    const int W = ctx.scaler.baseWidth(), H = ctx.scaler.baseHeight();
    switch (mode_) {
        case Mode::Main:       buildMain(ctx);       renderer_.drawMain(main_, W, H);             break;
        case Mode::Resolution: buildResolution(ctx); renderer_.drawResolution(resolution_, W, H); break;
        case Mode::Controls:   buildControls(ctx);   renderer_.drawControls(controls_, W, H);     break;
    }
}
