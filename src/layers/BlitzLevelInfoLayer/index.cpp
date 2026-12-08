#include "./index.hpp"
#include "../../utils/getLevelKey.hpp"
#include "../../utils/ui/findNodeByID.hpp"

using namespace geode::prelude;
using namespace blitz;

bool BlitzLevelInfoLayer::init(GJGameLevel *level, bool challenge)
{
    if (!LevelInfoLayer::init(level, challenge))
        return false;

    auto practiceModeBar = this->getChildByIDRecursive("practice-mode-bar");
    auto practiceModeLabel = this->getChildByIDRecursive("practice-mode-label");
    auto practiceModePercentage = this->getChildByIDRecursive("practice-mode-percentage");

    m_fields->m_startPosSprite = CircleButtonSprite::createWithSprite("startpos-button.png"_spr);

    m_fields->m_startposBtn = CCMenuItemSpriteExtra::create(m_fields->m_startPosSprite, this, menu_selector(BlitzLevelInfoLayer::onOpenStartPos));
    m_fields->m_startposBtn->setID("startpos-btn"_spr);
    m_fields->m_startPosSprite->setVisible(false);
    m_fields->m_startposBtn->setVisible(false);

    auto menu = findNodeByID(this, "left-side-menu", "LevelInfoLayer");

    if (menu)
    {
        menu->addChild(m_fields->m_startposBtn);
        menu->updateLayout();
    }
    else
    {
        m_fields->m_startPosSprite = nullptr;
        m_fields->m_startposBtn = nullptr;
    }

    replacePracticeBarWithProgression(getLevelKey(level), practiceModeBar, practiceModeLabel, practiceModePercentage);
    loadStartPosLevel();

    return true;
}

void BlitzLevelInfoLayer::loadStartPosLevel()
{
    auto levelId = m_level->m_levelID;
    std::string reqUrl = fmt::format("{}/levels/originalId:{}", API_URL, levelId);

    m_fields->m_listener.spawn(web::WebRequest().get(reqUrl),
                               [this](web::WebResponse value)
                               {
                                   if (value.ok())
                                   {
                                       auto data = value.json();
                                       auto json = data.ok().value();
                                       auto res = json.as<StartPosLevel>();

                                       if (!res.isErr())
                                       {
                                           auto resUnwraped = res.unwrap();

                                           if (resUnwraped.originalId > 0)
                                           {
                                               m_fields->m_startposLevel = resUnwraped;

                                               if (m_fields->m_startposBtn)
                                               {
                                                   m_fields->m_startPosSprite->setVisible(true);
                                                   m_fields->m_startposBtn->setVisible(true);
                                               }

                                               if (auto menu = this->getChildByIDRecursive("left-side-menu"))
                                                   menu->updateLayout();
                                           }
                                       }
                                       else
                                       {
                                           log::warn("Parse error: {}", res.unwrapErr());
                                       }
                                   }
                                   else
                                   {
                                       log::warn("Error while loading levels: {}", value.errorMessage());
                                   }
                               });
}

void BlitzLevelInfoLayer::onOpenStartPos(CCObject *sender)
{
    if (!m_fields->m_startposLevel || m_fields->m_startposLevel->levelId <= 0)
        return;

    auto levelBrowserLayer = LevelBrowserLayer::create(GJSearchObject::create(
        SearchType::Search,
        fmt::format("{}", m_fields->m_startposLevel->levelId)));
    auto scene = CCScene::create();
    scene->addChild(levelBrowserLayer);
    CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(.5f, scene));
}
