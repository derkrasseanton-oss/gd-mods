// Antons Werkzeugkasten - viele praktische Helfer fuer Geometry Dash
//
// Im Level:     Info im Pausenmenue, letzte Tode, Zeit pro Level, Pausen-Erinnerung
// Hauptmenue:   Spielzeit heute/gesamt, Weiterspielen-Knopf
// Editor:       Live-Anzeige (Objekte, Bauzeit, Uhrzeit, ungespeichert),
//               Speicher-Erinnerung, Auto-Speichern, Statistik im Editor-Pausenmenue
//
// Texte im Spiel sind ohne Umlaute, weil die GD-Schriftarten keine haben.

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/ui/Notification.hpp>

#include <ctime>
#include <deque>

using namespace geode::prelude;

// ---------------------------------------------------------------------------
// Hilfsfunktionen
// ---------------------------------------------------------------------------
namespace wk {
    bool on(char const* key) {
        return Mod::get()->getSettingValue<bool>(key);
    }

    int64_t num(char const* key) {
        return Mod::get()->getSettingValue<int64_t>(key);
    }

    int64_t getInt(std::string const& key) {
        return Mod::get()->getSavedValue<int64_t>(key, 0);
    }

    void addInt(std::string const& key, int64_t amount) {
        Mod::get()->setSavedValue<int64_t>(key, getInt(key) + amount);
    }

    std::string today() {
        auto t = geode::localtime(std::time(nullptr));
        return fmt::format("{:04}-{:02}-{:02}", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
    }

    std::string clock() {
        auto t = geode::localtime(std::time(nullptr));
        return fmt::format("{:02}:{:02}", t.tm_hour, t.tm_min);
    }

    std::string duration(int64_t seconds) {
        if (seconds < 60) return fmt::format("{}s", seconds);
        int64_t minutes = seconds / 60;
        if (minutes < 60) return fmt::format("{}m", minutes);
        return fmt::format("{}h {:02}m", minutes / 60, minutes % 60);
    }

    std::string levelKey(GJGameLevel* level) {
        if (!level) return "unbekannt";
        int id = level->m_levelID.value();
        if (id > 0) return fmt::format("id-{}", id);
        return fmt::format("lokal-{}", std::string(level->m_levelName));
    }

    // ---------------- Spielzeit ----------------
    void ensureToday() {
        auto day = today();
        if (Mod::get()->getSavedValue<std::string>("play-day", "") != day) {
            Mod::get()->setSavedValue<std::string>("play-day", day);
            Mod::get()->setSavedValue<int64_t>("play-today", 0);
        }
    }

    int64_t playToday() {
        ensureToday();
        return getInt("play-today");
    }

    // Spielzeit seit dem Start des Spiels (fuer die Pausen-Erinnerung)
    int64_t g_sessionPlaySeconds = 0;

    void addPlaySecond(GJGameLevel* level) {
        ensureToday();
        addInt("play-today", 1);
        addInt("play-total", 1);
        addInt("level-time-" + levelKey(level), 1);

        g_sessionPlaySeconds++;
        if (on("break-reminder")) {
            auto every = std::max<int64_t>(1, num("break-minutes")) * 60;
            if (g_sessionPlaySeconds % every == 0) {
                Notification::create(
                    fmt::format("Du spielst schon {}. Zeit fuer eine kurze Pause!", duration(g_sessionPlaySeconds)),
                    NotificationIcon::Info, 4.f
                )->show();
            }
        }
    }

    // ---------------- Editor ----------------
    int64_t g_unsavedSeconds = 0;
    int64_t g_editorSessionSeconds = 0;
    int64_t g_lastSaveReminder = 0;
}

// ---------------------------------------------------------------------------
// Im Level
// ---------------------------------------------------------------------------
class $modify(WkPlayLayer, PlayLayer) {
    struct Fields {
        int64_t secondsInLevel = 0;
        int attempts = 0;
        float bestRun = 0.f;
        std::deque<int> deaths;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        this->schedule(schedule_selector(WkPlayLayer::onWkTick), 1.f);
        return true;
    }

    void onWkTick(float) {
        if (m_isPaused || !m_level) return;
        m_fields->secondsInLevel++;
        wk::addPlaySecond(m_level);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->attempts++;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        bool wasDead = m_playerDied;
        PlayLayer::destroyPlayer(player, object);
        if (!wasDead && m_playerDied) {
            float percent = this->getCurrentPercent();
            auto f = m_fields.self();
            f->bestRun = std::max(f->bestRun, percent);
            f->deaths.push_front(static_cast<int>(percent));
            auto max = static_cast<size_t>(std::max<int64_t>(1, wk::num("death-history-count")));
            while (f->deaths.size() > max) f->deaths.pop_back();
        }
    }

    // fuer das Pausenmenue
    std::string wkInfoText() {
        auto f = m_fields.self();
        return fmt::format(
            "Uhrzeit: {}\nIn diesem Level: {}\nVersuche (Sitzung): {}\nBester Lauf (Sitzung): {}%",
            wk::clock(), wk::duration(f->secondsInLevel), f->attempts, static_cast<int>(f->bestRun)
        );
    }

    std::string wkDeathText() {
        auto f = m_fields.self();
        if (f->deaths.empty()) return "Letzte Tode: noch keine";
        std::string text = "Letzte Tode:";
        for (auto d : f->deaths) text += fmt::format(" {}%", d);
        return text;
    }
};

class $modify(WkPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto pl = static_cast<WkPlayLayer*>(PlayLayer::get());
        if (!pl) return;
        auto win = CCDirector::get()->getWinSize();
        float y = win.height - 8.f;

        if (wk::on("pause-info")) {
            auto label = CCLabelBMFont::create(pl->wkInfoText().c_str(), "bigFont.fnt");
            label->setID("info-label"_spr);
            label->setScale(0.3f);
            label->setAnchorPoint({0.f, 1.f});
            label->setAlignment(kCCTextAlignmentLeft);
            label->setPosition({8.f, y});
            this->addChild(label, 20);
            y -= label->getScaledContentSize().height + 4.f;
        }

        if (wk::on("death-history")) {
            auto label = CCLabelBMFont::create(pl->wkDeathText().c_str(), "bigFont.fnt");
            label->setID("death-label"_spr);
            label->setScale(0.3f);
            label->setAnchorPoint({0.f, 1.f});
            label->setPosition({8.f, y});
            label->setColor({255, 150, 150});
            // zu lange Zeilen verkleinern
            float maxWidth = win.width * 0.35f;
            if (label->getScaledContentSize().width > maxWidth) {
                label->setScale(0.3f * maxWidth / label->getScaledContentSize().width);
            }
            this->addChild(label, 20);
        }
    }
};

// ---------------------------------------------------------------------------
// Levelmenue: Zeit in diesem Level
// ---------------------------------------------------------------------------
class $modify(WkLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        // zuletzt angesehenes Online-Level fuer "Weiterspielen" merken
        if (level && level->m_levelID.value() > 0) {
            Mod::get()->setSavedValue<int64_t>("last-level-id", level->m_levelID.value());
        }

        if (wk::on("level-time")) {
            auto seconds = wk::getInt("level-time-" + wk::levelKey(level));
            auto win = CCDirector::get()->getWinSize();
            auto label = CCLabelBMFont::create(
                fmt::format("Deine Zeit hier: {}", wk::duration(seconds)).c_str(), "goldFont.fnt"
            );
            label->setID("level-time-label"_spr);
            label->setScale(0.4f);
            label->setAnchorPoint({1.f, 0.f});
            label->setPosition({win.width - 8.f, 6.f});
            this->addChild(label, 20);
        }
        return true;
    }
};

// ---------------------------------------------------------------------------
// Hauptmenue: Spielzeit + Weiterspielen
// ---------------------------------------------------------------------------
class $modify(WkMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto win = CCDirector::get()->getWinSize();

        if (wk::on("menu-playtime")) {
            auto label = CCLabelBMFont::create(
                fmt::format("Heute gespielt: {}   |   Gesamt: {}",
                    wk::duration(wk::playToday()), wk::duration(wk::getInt("play-total"))).c_str(),
                "bigFont.fnt"
            );
            label->setID("playtime-label"_spr);
            label->setScale(0.28f);
            label->setPosition({win.width / 2.f, 7.f});
            label->setOpacity(200);
            this->addChild(label, 50);
        }

        if (wk::on("continue-button") && wk::getInt("last-level-id") > 0) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
            spr->setScale(0.45f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(WkMenuLayer::onWkContinue));
            btn->setID("continue-button"_spr);

            if (auto bottom = this->getChildByID("bottom-menu")) {
                bottom->addChild(btn);
                bottom->updateLayout();
            } else {
                auto menu = CCMenu::create();
                menu->setID("continue-menu"_spr);
                menu->setPosition({win.width / 2.f + 150.f, 45.f});
                menu->addChild(btn);
                this->addChild(menu, 50);
            }
        }
        return true;
    }

    void onWkContinue(CCObject*) {
        auto id = static_cast<int>(wk::getInt("last-level-id"));
        auto level = GameLevelManager::get()->getSavedLevel(id);
        if (!level) {
            Notification::create("Letztes Level nicht gefunden", NotificationIcon::Error)->show();
            return;
        }
        CCDirector::get()->replaceScene(CCTransitionFade::create(0.5f, LevelInfoLayer::scene(level, false)));
    }
};

// ---------------------------------------------------------------------------
// Editor
// ---------------------------------------------------------------------------
class $modify(WkLevelEditorLayer, LevelEditorLayer) {
    bool saveLevel() {
        wk::g_unsavedSeconds = 0;
        wk::g_lastSaveReminder = 0;
        return LevelEditorLayer::saveLevel();
    }
};

class $modify(WkEditorUI, EditorUI) {
    struct Fields {
        CCLabelBMFont* hud = nullptr;
        std::string levelKey;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        wk::g_unsavedSeconds = 0;
        wk::g_editorSessionSeconds = 0;
        wk::g_lastSaveReminder = 0;
        m_fields->levelKey = wk::levelKey(editorLayer ? editorLayer->m_level : nullptr);

        if (wk::on("editor-hud")) {
            auto win = CCDirector::get()->getWinSize();
            bool top = Mod::get()->getSettingValue<std::string>("editor-hud-position") == "Oben";

            auto hud = CCLabelBMFont::create("", "bigFont.fnt");
            hud->setID("editor-hud"_spr);
            hud->setScale(0.28f);
            hud->setOpacity(210);
            if (top) {
                hud->setAnchorPoint({0.5f, 1.f});
                hud->setPosition({win.width / 2.f, win.height - 4.f});
            } else {
                hud->setAnchorPoint({0.5f, 0.f});
                hud->setPosition({win.width / 2.f, 100.f});
            }
            this->addChild(hud, 100);
            m_fields->hud = hud;
        }

        this->schedule(schedule_selector(WkEditorUI::onWkTick), 1.f);
        this->updateWkHud();
        return true;
    }

    void onWkTick(float) {
        if (!m_editorLayer) return;
        bool playtesting = m_editorLayer->m_playbackMode != PlaybackMode::Not;

        wk::g_editorSessionSeconds++;
        wk::g_unsavedSeconds++;
        wk::addInt("build-time-" + m_fields->levelKey, 1);
        wk::addInt("build-total", 1);

        // Auto-Speichern
        if (wk::on("editor-autosave") && !playtesting) {
            auto every = std::max<int64_t>(1, wk::num("autosave-minutes")) * 60;
            if (wk::g_unsavedSeconds >= every) {
                LocalLevelManager::get()->waitForSave(30.0);
                m_editorLayer->saveLevel();
                Notification::create("Level automatisch gespeichert", NotificationIcon::Success, 1.5f)->show();
            }
        }
        // Speicher-Erinnerung
        else if (wk::on("editor-save-reminder") && !playtesting) {
            auto every = std::max<int64_t>(1, wk::num("save-reminder-minutes")) * 60;
            if (wk::g_unsavedSeconds - wk::g_lastSaveReminder >= every) {
                wk::g_lastSaveReminder = wk::g_unsavedSeconds;
                Notification::create(
                    fmt::format("Seit {} nicht gespeichert! Speichern nicht vergessen.", wk::duration(wk::g_unsavedSeconds)),
                    NotificationIcon::Warning, 3.f
                )->show();
            }
        }

        this->updateWkHud();
    }

    void updateWkHud() {
        auto hud = m_fields->hud;
        if (!hud || !m_editorLayer) return;
        bool playtesting = m_editorLayer->m_playbackMode != PlaybackMode::Not;
        hud->setVisible(!playtesting);

        hud->setString(fmt::format(
            "Objekte: {}   |   Bauzeit: {}   |   Ungespeichert: {}   |   {}",
            m_editorLayer->m_objectCount.value(),
            wk::duration(wk::getInt("build-time-" + m_fields->levelKey)),
            wk::duration(wk::g_unsavedSeconds),
            wk::clock()
        ).c_str());
        hud->setColor(wk::g_unsavedSeconds >= 600 ? ccColor3B{255, 160, 120} : ccColor3B{255, 255, 255});
    }
};

class $modify(WkEditorPauseLayer, EditorPauseLayer) {
    void customSetup() {
        EditorPauseLayer::customSetup();
        if (!wk::on("editor-pause-stats") || !m_editorLayer) return;

        auto win = CCDirector::get()->getWinSize();
        auto key = wk::levelKey(m_editorLayer->m_level);
        auto label = CCLabelBMFont::create(fmt::format(
            "Objekte: {}   |   Bauzeit gesamt: {}   |   Diese Sitzung: {}   |   Alle Level: {}",
            m_editorLayer->m_objectCount.value(),
            wk::duration(wk::getInt("build-time-" + key)),
            wk::duration(wk::g_editorSessionSeconds),
            wk::duration(wk::getInt("build-total"))
        ).c_str(), "goldFont.fnt");
        label->setID("stats-label"_spr);
        label->setScale(0.38f);
        float maxWidth = win.width - 20.f;
        if (label->getScaledContentSize().width > maxWidth) {
            label->setScale(0.38f * maxWidth / label->getScaledContentSize().width);
        }
        label->setPosition({win.width / 2.f, 10.f});
        this->addChild(label, 20);
    }
};
