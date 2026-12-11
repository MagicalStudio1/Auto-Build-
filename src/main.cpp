// Magical - single-file version (all code merged into src/main.cpp)
#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <functional>
using namespace geode::prelude;

// ===== Themes =====
// NOTE: object IDs below are PLACEHOLDERS. Tune them in-editor for each theme.
struct DecoRule {
    int objectID;      // decoration object to place
    float scale;       // relative scale
    float offsetX;     // offset from the source block (in units, 30 = 1 block)
    float offsetY;
    int zOrder;        // draw order (negative = behind)
    int colorChannel;  // GD color channel to assign (0 = leave default)
    float chance;      // 0..1 base probability, multiplied by intensity
};

struct DecoTheme {
    const char* name;
    std::vector<DecoRule> onSolid;   // rules applied to solid blocks
    std::vector<DecoRule> onHazard;  // rules applied to spikes/hazards
};

inline std::vector<DecoTheme> const& allThemes() {
    static std::vector<DecoTheme> const themes = {
        {"Nightmare", {{1, 0.5f, 0, 0, -3, 1005, 0.5f}}, {{8, 0.4f, 0, 15, -2, 1005, 0.3f}}},
        {"Neon",      {{1, 0.8f, 0, 0, -3, 1004, 0.6f}}, {{8, 0.3f, 0, 10, -2, 1004, 0.2f}}},
        {"Candy",     {{1, 0.6f, 0, 0, -3, 1003, 0.5f}}, {}},
        {"Voltage",   {{1, 0.7f, 0, 0, -3, 1002, 0.5f}}, {{8, 0.4f, 0, 12, -2, 1002, 0.3f}}},
        {"Frost",     {{1, 0.5f, 0, 0, -3, 1001, 0.5f}}, {{8, 0.3f, 0, 10, -2, 1001, 0.3f}}},
        {"Fortress",  {{1, 0.9f, 0, 0, -3, 1005, 0.4f}}, {}},
        {"Skyline",   {{1, 0.6f, 0, 0, -4, 1004, 0.4f}}, {}},
        {"Moonlit",   {{1, 0.5f, 0, 0, -3, 1003, 0.4f}}, {{8, 0.3f, 0, 10, -2, 1003, 0.2f}}},
    };
    return themes;
}

// ===== Engine =====
class AutoDecoEngine {
public:
    // Applies a theme to every solid/hazard in the editor. Returns created objects.
    static std::vector<GameObject*> apply(
        LevelEditorLayer* lel, DecoTheme const& theme, int intensityPercent
    );
    static void revert(LevelEditorLayer* lel, std::vector<GameObject*> const& created);
};

// Deterministic hash -> [0,1): same layout + theme gives same result every time.
// Positions are rounded to whole units first: converting an out-of-range float
// (e.g. x * 73856093.f for any ordinary editor position) to uint32_t is undefined behaviour.
static float hash01(float x, float y, int salt) {
    auto ix = static_cast<uint32_t>(static_cast<int32_t>(std::lround(x)));
    auto iy = static_cast<uint32_t>(static_cast<int32_t>(std::lround(y)));
    uint32_t h = (ix * 73856093u) ^ (iy * 19349663u) ^ (static_cast<uint32_t>(salt) * 83492791u);
    h ^= h >> 13; h *= 0x5bd1e995; h ^= h >> 15;
    return (h & 0xFFFFFF) / float(0x1000000);
}

static void place(
    LevelEditorLayer* lel, GameObject* src, std::vector<DecoRule> const& rules,
    float intensity, int salt, std::vector<GameObject*>& out
) {
    auto pos = src->getPosition();
    for (size_t i = 0; i < rules.size(); ++i) {
        auto const& r = rules[i];
        if (hash01(pos.x, pos.y, salt + static_cast<int>(i)) > r.chance * intensity) continue;

        auto deco = lel->createObject(r.objectID, ccp(pos.x + r.offsetX, pos.y + r.offsetY), true);
        if (!deco) continue;
        deco->setScale(r.scale);
        deco->m_zOrder = r.zOrder;
        // Colour channel assignment: verify field names against current bindings.
        if (r.colorChannel && deco->m_baseColor) deco->m_baseColor->m_colorID = r.colorChannel;
        out.push_back(deco);
    }
}

std::vector<GameObject*> AutoDecoEngine::apply(
    LevelEditorLayer* lel, DecoTheme const& theme, int intensityPercent
) {
    std::vector<GameObject*> created;
    float intensity = std::clamp(intensityPercent, 0, 100) / 100.f;
    if (intensity <= 0.f) return created;

    // Snapshot first: we add objects while iterating.
    std::vector<GameObject*> sources;
    for (auto obj : CCArrayExt<GameObject*>(lel->m_objects)) sources.push_back(obj);

    int salt = static_cast<int>(std::hash<std::string>{}(theme.name) & 0xFFFF);
    for (auto obj : sources) {
        switch (obj->m_objectType) {
            case GameObjectType::Solid:  place(lel, obj, theme.onSolid, intensity, salt, created); break;
            case GameObjectType::Hazard: place(lel, obj, theme.onHazard, intensity, salt, created); break;
            default: break;
        }
    }
    return created;
}

void AutoDecoEngine::revert(LevelEditorLayer* lel, std::vector<GameObject*> const& created) {
    for (auto obj : created) lel->removeObject(obj, true);
}

// ===== Popup =====
class AutoDecoPopup : public geode::Popup {
public:
    static AutoDecoPopup* create(LevelEditorLayer* lel);
    void onClose(cocos2d::CCObject*) override; // public in Geode v6

protected:
    bool init(LevelEditorLayer* lel);
    void onPrev(cocos2d::CCObject*);
    void onNext(cocos2d::CCObject*);
    void onPreview(cocos2d::CCObject*);
    void onDecorate(cocos2d::CCObject*);
    void onSlider(cocos2d::CCObject*);
    void refresh();
    void clearPreview();

    LevelEditorLayer* m_lel = nullptr;
    cocos2d::CCLabelBMFont* m_themeLabel = nullptr;
    cocos2d::CCLabelBMFont* m_percentLabel = nullptr;
    Slider* m_slider = nullptr;
    size_t m_index = 1; // Neon by default
    std::vector<GameObject*> m_preview;
};

AutoDecoPopup* AutoDecoPopup::create(LevelEditorLayer* lel) {
    auto ret = new AutoDecoPopup();
    if (ret->init(lel)) { ret->autorelease(); return ret; }
    delete ret;
    return nullptr;
}

bool AutoDecoPopup::init(LevelEditorLayer* lel) {
    if (!Popup::init(340.f, 220.f, "GJ_square01.png")) return false;
    m_lel = lel;
    this->setTitle("Magical");

    auto center = m_mainLayer->getContentSize() / 2;

    m_themeLabel = CCLabelBMFont::create("", "goldFont.fnt");
    m_themeLabel->setPosition(center.width, center.height + 40);
    m_mainLayer->addChild(m_themeLabel);

    auto menu = CCMenu::create();
    menu->setPosition(0, 0);
    m_mainLayer->addChild(menu);

    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    auto prev = CCMenuItemSpriteExtra::create(prevSpr, this, menu_selector(AutoDecoPopup::onPrev));
    auto next = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(AutoDecoPopup::onNext));
    prev->setPosition(center.width - 120, center.height + 40);
    next->setPosition(center.width + 120, center.height + 40);
    menu->addChild(prev);
    menu->addChild(next);

    m_slider = Slider::create(this, menu_selector(AutoDecoPopup::onSlider), 0.8f);
    m_slider->setPosition(center.width, center.height - 5);
    m_slider->setValue(Mod::get()->getSettingValue<int64_t>("default-density") / 100.f);
    m_mainLayer->addChild(m_slider);

    m_percentLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_percentLabel->setScale(0.5f);
    m_percentLabel->setPosition(center.width, center.height + 15);
    m_mainLayer->addChild(m_percentLabel);

    auto previewBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Preview", "goldFont.fnt", "GJ_button_02.png", 0.8f),
        this, menu_selector(AutoDecoPopup::onPreview));
    auto decoBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Decorate", "goldFont.fnt", "GJ_button_01.png", 0.8f),
        this, menu_selector(AutoDecoPopup::onDecorate));
    previewBtn->setPosition(center.width - 70, 35);
    decoBtn->setPosition(center.width + 70, 35);
    menu->addChild(previewBtn);
    menu->addChild(decoBtn);

    // Honour the "default-theme" setting (previously declared but never read).
    auto const& themes = allThemes();
    auto defaultTheme = Mod::get()->getSettingValue<std::string>("default-theme");
    for (size_t i = 0; i < themes.size(); ++i) {
        if (defaultTheme == themes[i].name) { m_index = i; break; }
    }

    this->refresh();
    return true;
}

void AutoDecoPopup::refresh() {
    auto const& t = allThemes();
    m_themeLabel->setString(fmt::format("{}  {}/{}", t[m_index].name, m_index + 1, t.size()).c_str());
    int pct = static_cast<int>(m_slider->getValue() * 100.f + 0.5f);
    m_percentLabel->setString(fmt::format("{}%", pct).c_str());
}

void AutoDecoPopup::onPrev(CCObject*) { this->clearPreview(); auto n = allThemes().size(); m_index = (m_index + n - 1) % n; this->refresh(); }
void AutoDecoPopup::onNext(CCObject*) { this->clearPreview(); m_index = (m_index + 1) % allThemes().size(); this->refresh(); }
void AutoDecoPopup::onSlider(CCObject*) { this->refresh(); }

void AutoDecoPopup::clearPreview() {
    if (m_preview.empty()) return;
    AutoDecoEngine::revert(m_lel, m_preview);
    m_preview.clear();
}

void AutoDecoPopup::onPreview(CCObject*) {
    this->clearPreview();
    int pct = static_cast<int>(m_slider->getValue() * 100.f + 0.5f);
    m_preview = AutoDecoEngine::apply(m_lel, allThemes()[m_index], pct);
}

void AutoDecoPopup::onDecorate(CCObject*) {
    if (m_preview.empty()) this->onPreview(nullptr);
    m_preview.clear(); // keep the objects
    Popup::onClose(nullptr);
}

void AutoDecoPopup::onClose(CCObject* sender) {
    this->clearPreview(); // closing without Decorate discards the preview
    Popup::onClose(sender);
}

// ===== Editor hook =====
class $modify(AutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;

        if (auto menu = this->getChildByID("undo-menu")) {
            auto spr = ButtonSprite::create("Deco", "goldFont.fnt", "GJ_button_04.png", 0.6f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AutoDecoEditorUI::onAutoDeco));
            btn->setID("auto-deco-button"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onAutoDeco(CCObject*) {
        AutoDecoPopup::create(m_editorLayer)->show();
    }
};
