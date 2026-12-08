#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include "AutoDecoPopup.hpp"
using namespace geode::prelude;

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
