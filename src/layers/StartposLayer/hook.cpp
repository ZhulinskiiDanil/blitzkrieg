#include "./index.hpp"
#include <Geode/modify/LevelSearchLayer.hpp>
#include "../../utils/ui/findNodeByID.hpp"

using namespace geode::prelude;
using namespace blitz;

class $modify(MyLevelSearchLayer, LevelSearchLayer)
{
    bool init(int type)
    {
        if (!LevelSearchLayer::init(type))
            return false;

        auto filterMenu = findNodeByID(this, "other-filter-menu", "LevelSearchLayer");

        if (!filterMenu)
            return true;

        auto startposBtnSpr = CircleButtonSprite::createWithSprite("startpos-button.png"_spr);
        startposBtnSpr->setScale(0.8f);
        auto startposBtn = CCMenuItemSpriteExtra::create(startposBtnSpr, this, menu_selector(MyLevelSearchLayer::onStartposBtn));
        startposBtn->setID("startpos-button"_spr);
        filterMenu->addChild(startposBtn);
        filterMenu->updateLayout();

        return true;
    }

    void onStartposBtn(CCObject *sender)
    {
        CCDirector::get()->pushScene(CCTransitionFade::create(0.5f, BlitzStartPosLayer::scene()));
    }
};
