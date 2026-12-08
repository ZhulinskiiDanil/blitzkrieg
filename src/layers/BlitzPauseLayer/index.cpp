#include "./index.hpp"
#include "../../utils/getLevelKey.hpp"
#include "../../utils/ui/findNodeByID.hpp"

using namespace geode::prelude;
using namespace blitz;

void BlitzPauseLayer::customSetup()
{
    PauseLayer::customSetup();
    auto level = PlayLayer::get()->m_level;
    // Since 2.2091 the pause menu nodes live inside "main-layer", not in the layer itself
    auto leftMenu = findNodeByID(this, "left-button-menu", "PauseLayer");

    auto modCircleLogo = CCSprite::create("logo-circle.png"_spr);
    auto modBtn = CCMenuItemExt::createSpriteExtra(modCircleLogo, [this](auto)
                                                   { onPopup(); });
    modBtn->setScale(0.8f);
    modBtn->m_baseScale = modBtn->getScale();

    modBtn->setID("blitzkrieg-button");

    if (leftMenu)
    {
        leftMenu->addChild(modBtn);
        leftMenu->updateLayout();
    }

    std::string levelId = getLevelKey(level);

    // Two bars, normal and practice: only with the "legacy pause progress" option of the game
    if (auto practiceModeBar = this->getChildByIDRecursive("practice-progress-bar"))
    {
        auto practiceModeLabel = this->getChildByIDRecursive("practice-mode-label");
        auto practiceModePercentage = this->getChildByIDRecursive("practice-progress-label");

        replacePracticeBarWithProgression(levelId, practiceModeBar, practiceModeLabel, practiceModePercentage);
    }
    // Since 2.2091 the default is one bar for the current mode. Platformers have no percentage
    else if (level && !level->isPlatformer())
    {
        addProgressionBarToPause(levelId, findNodeByID(this, "progress-bar", "PauseLayer"));
    }
}

void BlitzPauseLayer::onQuit(CCObject *sender)
{
    m_fields->m_listener.destroy();
    PauseLayer::onQuit(sender);
}

void BlitzPauseLayer::onPopup()
{
    const auto level = PlayLayer::get()->m_level;
    BlitzkriegPopup::create(level)->show();
}
