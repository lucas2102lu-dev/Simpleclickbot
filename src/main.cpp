#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <vector>

using namespace geode::prelude;

enum class BotMode {
    Off,
    Recording,
    Playing
};

struct MacroAction {
    int frame;
    int button;
    bool push;
    bool player1;
};

static BotMode g_mode = BotMode::Off;
static std::vector<MacroAction> g_macro;
static int g_currentFrame = 0;
static size_t g_playbackIndex = 0;
static bool g_isBotAction = false;

class $modify(ClickBotBaseLayer, GJBaseGameLayer) {
    void processCommands(float dt) {
        GJBaseGameLayer::processCommands(dt);

        if (!PlayLayer::get()) return;

        if (g_mode == BotMode::Recording || g_mode == BotMode::Playing) {
            g_currentFrame++;
        }

        if (g_mode == BotMode::Playing) {
            while (g_playbackIndex < g_macro.size() && g_macro[g_playbackIndex].frame <= g_currentFrame) {
                const auto& action = g_macro[g_playbackIndex];
                g_isBotAction = true;
                this->handleButton(action.push, action.button, action.player1);
                g_isBotAction = false;
                g_playbackIndex++;
            }
        }
    }

    void handleButton(bool push, int button, bool player1) {
        if (g_mode == BotMode::Playing && !g_isBotAction) {
            return;
        }

        if (g_mode == BotMode::Recording && !g_isBotAction) {
            g_macro.push_back({g_currentFrame, button, push, player1});
        }

        GJBaseGameLayer::handleButton(push, button, player1);
    }
};

class $modify(ClickBotPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* statusLabel = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        g_currentFrame = 0;
        g_playbackIndex = 0;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto label = CCLabelBMFont::create("Bot: OFF", "bigFont.fnt");
        label->setScale(0.45f);
        m_fields->statusLabel = label;

        auto btn = CCMenuItemSpriteExtra::create(
            label,
            this,
            menu_selector(ClickBotPlayLayer::onToggleBot)
        );

        auto menu = CCMenu::create();
        menu->addChild(btn);
        menu->setPosition({winSize.width - 70.f, winSize.height - 25.f});
        menu->setZOrder(100);
        this->addChild(menu);

        this->updateLabel();
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        g_currentFrame = 0;
        g_playbackIndex = 0;

        if (g_mode == BotMode::Recording) {
            g_macro.clear();
        }
    }

    void onQuit() {
        g_mode = BotMode::Off;
        PlayLayer::onQuit();
    }

    void updateLabel() {
        if (!m_fields->statusLabel) return;

        switch (g_mode) {
            case BotMode::Off:
                m_fields->statusLabel->setString("Bot: OFF");
                m_fields->statusLabel->setColor({255, 255, 255});
                break;
            case BotMode::Recording:
                m_fields->statusLabel->setString("Bot: REC");
                m_fields->statusLabel->setColor({255, 80, 80});
                break;
            case BotMode::Playing:
                m_fields->statusLabel->setString("Bot: PLAY");
                m_fields->statusLabel->setColor({80, 255, 80});
                break;
        }
    }

    void onToggleBot(CCObject*) {
        if (g_mode == BotMode::Off) {
            g_mode = BotMode::Recording;
            g_macro.clear();
            g_currentFrame = 0;
        } else if (g_mode == BotMode::Recording) {
            g_mode = BotMode::Playing;
            g_playbackIndex = 0;
            this->resetLevel();
        } else {
            g_mode = BotMode::Off;
        }
        this->updateLabel();
    }
};
