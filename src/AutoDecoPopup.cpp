#include "AutoDecoPopup.hpp"
#include "AutoDecoEngine.hpp"
using namespace geode::prelude;

AutoDecoPopup* AutoDecoPopup::create(LevelEditorLayer* lel) {
    auto ret = new AutoDecoPopup();
    if (ret->init(lel)) { ret->autorelease(); return ret; }
    delete ret;
    return nullptr;
}

bool AutoDecoPopup::init(LevelEditorLayer* lel) {
    if (!Popup::init(340.f, 220.f, "GJ_square01.png")) return false;
    m_lel = lel;
    this->setTitle("Auto Deco");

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
