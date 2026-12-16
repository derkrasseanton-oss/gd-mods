// Antons Helfer - 5 Features in einer Geode-Mod
//  1. Save-Erinnerung
//  2. Rage-Quit-Zaehler
//  3. Rekord-Konfetti
//  4. Tagesziel
//  5. Level-Notizen
//
// Hinweis: Texte im Spiel sind ohne Umlaute geschrieben, weil die
// Schriftarten von Geometry Dash keine ae/oe/ue-Zeichen haben.

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/AccountLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/Notification.hpp>

#include <ctime>
#include <random>

using namespace geode::prelude;

// ---------------------------------------------------------------------------
// Hilfsfunktionen
// ---------------------------------------------------------------------------
namespace helfer {
    bool setting(char const* key) {
        return Mod::get()->getSettingValue<bool>(key);
    }

    int64_t now() {
        return static_cast<int64_t>(std::time(nullptr));
    }

    std::string today() {
        auto t = geode::localtime(std::time(nullptr));
        return fmt::format("{:04}-{:02}-{:02}", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
    }

    // Eindeutiger Schluessel pro Level (Online-ID oder Name bei eigenen Levels)
    std::string levelKey(GJGameLevel* level) {
        if (!level) return "unbekannt";
        int id = level->m_levelID.value();
        if (id > 0) return fmt::format("id-{}", id);
        return fmt::format("lokal-{}", std::string(level->m_levelName));
    }

    // ---------------- Rage-Quits ----------------
    int64_t getRageQuits(GJGameLevel* level) {
        return Mod::get()->getSavedValue<int64_t>("ragequits-" + levelKey(level), 0);
    }

    int64_t addRageQuit(GJGameLevel* level) {
        auto n = getRageQuits(level) + 1;
        Mod::get()->setSavedValue<int64_t>("ragequits-" + levelKey(level), n);
        return n;
    }

    // ---------------- Notizen ----------------
    std::string getNote(std::string const& key) {
        return Mod::get()->getSavedValue<std::string>("note-" + key, "");
    }

    void setNote(std::string const& key, std::string const& text) {
        Mod::get()->setSavedValue<std::string>("note-" + key, text);
    }

    // ---------------- Tagesziel ----------------
    bool goalIsCompletions() {
        return Mod::get()->getSettingValue<std::string>("goal-type") == "Level geschafft";
    }

    void ensureGoalDay() {
        auto mod = Mod::get();
        auto day = today();
        if (mod->getSavedValue<std::string>("goal-day", "") != day) {
            mod->setSavedValue<std::string>("goal-day", day);
            mod->setSavedValue<int64_t>("goal-attempts", 0);
            mod->setSavedValue<int64_t>("goal-completions", 0);
            mod->setSavedValue<bool>("goal-celebrated", false);
        }
    }

    struct GoalProgress {
        int64_t current;
        int64_t target;
        char const* unit;
    };

    GoalProgress goalProgress() {
        ensureGoalDay();
        auto mod = Mod::get();
        bool completions = goalIsCompletions();
        return {
            mod->getSavedValue<int64_t>(completions ? "goal-completions" : "goal-attempts", 0),
            std::max<int64_t>(1, mod->getSettingValue<int64_t>("goal-amount")),
            completions ? "Level" : "Versuche"
        };
    }

    void addGoalProgress(bool completion) {
        if (!setting("daily-goal")) return;
        ensureGoalDay();
        auto mod = Mod::get();
        auto key = completion ? "goal-completions" : "goal-attempts";
        mod->setSavedValue<int64_t>(key, mod->getSavedValue<int64_t>(key, 0) + 1);

        auto p = goalProgress();
        if (p.current >= p.target && !mod->getSavedValue<bool>("goal-celebrated", false)) {
            mod->setSavedValue<bool>("goal-celebrated", true);
            Notification::create("Tagesziel geschafft!", NotificationIcon::Success, 3.f)->show();
        }
    }

    // ---------------- Save-Erinnerung ----------------
    // Gibt einen Text zurueck, wenn erinnert werden soll, sonst leer.
    std::string saveReminderText() {
        auto am = GJAccountManager::get();
        if (!am || am->m_accountID <= 0) {
            return "Du bist <cr>nicht eingeloggt</c>! Ohne Account kann dein "
                   "Fortschritt verloren gehen. Erstelle einen Account oder logge dich ein.";
        }
        auto last = Mod::get()->getSavedValue<int64_t>("last-backup", 0);
        if (last == 0) {
            return "Ich weiss noch nicht, wann du deinen Account zuletzt gesichert hast. "
                   "Druecke jetzt einmal auf <cg>Save</c>, damit nichts verloren geht!";
        }
        auto days = (now() - last) / 86400;
        if (days >= Mod::get()->getSettingValue<int64_t>("reminder-days")) {
            return fmt::format(
                "Dein Account wurde seit <cr>{} Tagen</c> nicht gesichert! "
                "Wenn er verloren geht, ist dein Fortschritt weg.", days
            );
        }
        return "";
    }

    void openAccountLayer() {
        auto layer = AccountLayer::create();
        layer->showLayer(false);
        if (!layer->getParent()) {
            if (auto scene = CCDirector::get()->getRunningScene()) {
                scene->addChild(layer, 100);
            }
        }
    }

    // ---------------- Konfetti ----------------
    void spawnConfetti() {
        auto scene = CCDirector::get()->getRunningScene();
        if (!scene) return;
        auto win = CCDirector::get()->getWinSize();

        auto root = CCNode::create();
        root->setID("confetti"_spr);
        scene->addChild(root, 9999);

        static std::mt19937 rng{std::random_device{}()};
        std::uniform_real_distribution<float> randX(0.f, win.width);
        std::uniform_real_distribution<float> randY(0.f, 80.f);
        std::uniform_real_distribution<float> randTime(1.4f, 2.6f);
        std::uniform_real_distribution<float> randDrift(-60.f, 60.f);
        std::uniform_real_distribution<float> randRot(-540.f, 540.f);
        std::uniform_int_distribution<int> randColor(0, 5);

        ccColor4B const colors[] = {
            {255, 70, 70, 255}, {255, 200, 40, 255}, {80, 220, 90, 255},
            {60, 170, 255, 255}, {200, 90, 255, 255}, {255, 255, 255, 255},
        };

        for (int i = 0; i < 80; i++) {
            auto piece = CCLayerColor::create(colors[randColor(rng)], 5.f, 9.f);
            piece->ignoreAnchorPointForPosition(false);
            piece->setAnchorPoint({0.5f, 0.5f});
            piece->setPosition({randX(rng), win.height + 10.f + randY(rng)});
            root->addChild(piece);

            float t = randTime(rng);
            piece->runAction(CCSpawn::create(
                CCMoveBy::create(t, {randDrift(rng), -(win.height + 120.f)}),
                CCRotateBy::create(t, randRot(rng)),
                CCSequence::create(CCDelayTime::create(t * 0.7f), CCFadeOut::create(t * 0.3f), nullptr),
                nullptr
            ));
        }

        auto label = CCLabelBMFont::create("NEUER REKORD!", "goldFont.fnt");
        label->setPosition({win.width / 2.f, win.height * 0.75f});
        label->setScale(0.f);
        root->addChild(label, 10);
        label->runAction(CCSequence::create(
            CCEaseBackOut::create(CCScaleTo::create(0.35f, 1.1f)),
            CCDelayTime::create(1.3f),
            CCFadeOut::create(0.4f),
            nullptr
        ));

        root->runAction(CCSequence::create(CCDelayTime::create(3.2f), CCRemoveSelf::create(), nullptr));
    }
}

// ---------------------------------------------------------------------------
// Notizen-Popup
// ---------------------------------------------------------------------------
class NotesPopup : public Popup {
protected:
    std::string m_key;

    bool init(std::string key, std::string const& levelName) {
        if (!Popup::init(360.f, 230.f)) return false;
        m_key = std::move(key);

        this->setTitle(fmt::format("Notizen: {}", levelName), "goldFont.fnt", 0.6f);

        auto input = TextInput::createMultiline({320.f, 150.f}, "Schreib hier deine Notizen...", "chatFont.fnt");
        input->setCommonFilter(CommonFilter::Any);
        input->setMaxCharCount(600);
        input->setString(helfer::getNote(m_key));
        input->setCallback([key = m_key](std::string const& text) {
            helfer::setNote(key, text);
        });
        m_mainLayer->addChildAtPosition(input, Anchor::Center, {0.f, -12.f});

        return true;
    }

public:
    static NotesPopup* create(GJGameLevel* level) {
        auto ret = new NotesPopup();
        if (ret->init(helfer::levelKey(level), level ? std::string(level->m_levelName) : "Level")) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// ---------------------------------------------------------------------------
// 1 + 4: Hauptmenue (Save-Erinnerung + Tagesziel-Leiste)
// ---------------------------------------------------------------------------
class $modify(HelferMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (helfer::setting("daily-goal")) {
            this->addGoalBar();
        }

        // Nur einmal pro Spielstart erinnern
        static bool s_checked = false;
        if (!s_checked && helfer::setting("save-reminder")) {
            s_checked = true;
            auto text = helfer::saveReminderText();
            if (!text.empty()) {
                // kurz warten, bis der Szenenwechsel fertig ist
                this->runAction(CCSequence::create(
                    CCDelayTime::create(0.6f),
                    CallFuncExt::create([text]() {
                        createQuickPopup(
                            "Account sichern!", text, "Spaeter", "Jetzt sichern",
                            [](FLAlertLayer*, bool btn2) {
                                if (btn2) helfer::openAccountLayer();
                            }
                        );
                    }),
                    nullptr
                ));
            }
        }
        return true;
    }

    void addGoalBar() {
        auto win = CCDirector::get()->getWinSize();
        auto p = helfer::goalProgress();
        bool done = p.current >= p.target;
        float ratio = std::min(1.f, static_cast<float>(p.current) / static_cast<float>(p.target));

        constexpr float barW = 110.f;
        constexpr float barH = 6.f;

        auto node = CCNode::create();
        node->setID("daily-goal"_spr);
        node->setPosition({win.width / 2.f, win.height - 9.f});
        this->addChild(node, 50);

        auto label = CCLabelBMFont::create(
            done ? fmt::format("Tagesziel: {}/{} {} - geschafft!", p.current, p.target, p.unit).c_str()
                 : fmt::format("Tagesziel: {}/{} {}", p.current, p.target, p.unit).c_str(),
            "bigFont.fnt"
        );
        label->setScale(0.28f);
        label->setAnchorPoint({1.f, 0.5f});
        label->setPosition({-6.f, 0.f});
        if (done) label->setColor({120, 255, 120});
        node->addChild(label);

        auto bg = CCLayerColor::create({0, 0, 0, 140}, barW, barH);
        bg->setPosition({0.f, -barH / 2.f});
        node->addChild(bg);

        if (ratio > 0.f) {
            auto fill = CCLayerColor::create(
                done ? ccColor4B{80, 230, 90, 255} : ccColor4B{255, 200, 40, 255},
                barW * ratio, barH
            );
            fill->setPosition({0.f, -barH / 2.f});
            node->addChild(fill);
        }
    }
};

// Merkt sich, wann der Account erfolgreich gesichert wurde
class $modify(HelferAccountLayer, AccountLayer) {
    void backupAccountFinished() {
        AccountLayer::backupAccountFinished();
        Mod::get()->setSavedValue<int64_t>("last-backup", helfer::now());
    }
};

// ---------------------------------------------------------------------------
// 2 + 3 + 4: Im Level (Rage-Quits, Konfetti, Tagesziel)
// ---------------------------------------------------------------------------
class $modify(HelferPlayLayer, PlayLayer) {
    // Jeder Neustart = ein neuer Versuch
    void resetLevel() {
        PlayLayer::resetLevel();
        if (!m_isPracticeMode) {
            helfer::addGoalProgress(false);
        }
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        if (!m_isPracticeMode && !m_isTestMode) {
            helfer::addGoalProgress(true);
        }
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
        if (helfer::setting("confetti")) {
            helfer::spawnConfetti();
        }
    }

    void onQuit() {
        // Rage-Quit = Level verlassen, ohne es geschafft zu haben,
        // waehrend der Versuch schon laeuft (nicht direkt bei 0 %)
        if (helfer::setting("rage-quit-counter") && m_level && !m_hasCompletedLevel
            && (getCurrentPercent() > 0.f || m_isPlatformer)) {
            auto n = helfer::addRageQuit(m_level);
            Notification::create(
                fmt::format("Rage-Quit Nr. {} gezaehlt!", n), NotificationIcon::Warning, 2.f
            )->show();
        }
        PlayLayer::onQuit();
    }
};

// ---------------------------------------------------------------------------
// 2 + 5: Pausenmenue (Rage-Quit-Anzeige + Notizen-Knopf)
// ---------------------------------------------------------------------------
class $modify(HelferPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto pl = PlayLayer::get();
        if (!pl || !pl->m_level) return;
        auto win = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();
        menu->setID("helfer-menu"_spr);
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 20);

        if (helfer::setting("level-notes")) {
            auto spr = ButtonSprite::create("Notizen", "bigFont.fnt", "GJ_button_01.png", 0.8f);
            spr->setScale(0.55f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(HelferPauseLayer::onHelferNotes));
            btn->setID("notes-button"_spr);
            btn->setPosition({win.width - 48.f, 22.f});
            menu->addChild(btn);
        }

        if (helfer::setting("rage-quit-counter")) {
            auto label = CCLabelBMFont::create(
                fmt::format("Rage-Quits: {}", helfer::getRageQuits(pl->m_level)).c_str(), "goldFont.fnt"
            );
            label->setID("ragequit-label"_spr);
            label->setScale(0.45f);
            label->setPosition({win.width - 48.f, 44.f});
            this->addChild(label, 20);
        }
    }

    void onHelferNotes(CCObject*) {
        if (auto pl = PlayLayer::get()) {
            if (auto popup = NotesPopup::create(pl->m_level)) popup->show();
        }
    }
};

// ---------------------------------------------------------------------------
// 2 + 5: Levelmenue (Rage-Quit-Anzeige + Notizen-Knopf)
// ---------------------------------------------------------------------------
class $modify(HelferLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        auto win = CCDirector::get()->getWinSize();

        if (helfer::setting("rage-quit-counter")) {
            auto n = helfer::getRageQuits(level);
            auto text = n == 0 ? std::string("Noch nie rage-gequittet")
                               : fmt::format("Du hast dieses Level {}x rage-gequittet", n);
            auto label = CCLabelBMFont::create(text.c_str(), "goldFont.fnt");
            label->setID("ragequit-label"_spr);
            label->setScale(0.4f);
            label->setAnchorPoint({0.f, 0.f});
            label->setPosition({8.f, 6.f});
            this->addChild(label, 20);
        }

        if (helfer::setting("level-notes")) {
            auto menu = CCMenu::create();
            menu->setID("helfer-menu"_spr);
            menu->setPosition({0.f, 0.f});
            this->addChild(menu, 20);

            auto spr = ButtonSprite::create("Notizen", "bigFont.fnt", "GJ_button_01.png", 0.8f);
            spr->setScale(0.5f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(HelferLevelInfoLayer::onHelferNotes));
            btn->setID("notes-button"_spr);
            btn->setPosition({45.f, 32.f});
            menu->addChild(btn);
        }
        return true;
    }

    void onHelferNotes(CCObject*) {
        if (auto popup = NotesPopup::create(m_level)) popup->show();
    }
};
