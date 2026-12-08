#include "./index.hpp"
#include "../../utils/getLevelKey.hpp"
#include "../../utils/ui/findNodeByID.hpp"

using namespace geode::prelude;
using namespace blitz;

void BlitzEndLevelLayer::customSetup()
{
    EndLevelLayer::customSetup();
    auto hideLayerMenu = findNodeByID(this, "hide-layer-menu", "EndLevelLayer");
    m_fields->m_logoSpr = CCSprite::create("logo-circle.png"_spr);
    m_fields->m_logoSpr->setOpacity(255 * .5f);
    m_fields->m_modBtn = CCMenuItemExt::createSpriteExtra(m_fields->m_logoSpr, [this](auto)
                                                          { onPopup(); });
    m_fields->m_modBtn->setScale(0.8f);
    m_fields->m_modBtn->m_baseScale = m_fields->m_modBtn->getScale();

    m_fields->m_modBtn->setID("blitzkrieg-button");

    if (!hideLayerMenu)
    {
        m_fields->m_logoSpr = nullptr;
        m_fields->m_modBtn = nullptr;
        return;
    }

    hideLayerMenu->addChild(m_fields->m_modBtn);
    hideLayerMenu->updateLayout();
}

void BlitzEndLevelLayer::onPopup()
{
    auto level = PlayLayer::get()->m_level;
    BlitzkriegPopup::create(level)->show();
}
