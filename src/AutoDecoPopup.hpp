#pragma once
#include <Geode/Geode.hpp>
#include "Themes.hpp"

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
