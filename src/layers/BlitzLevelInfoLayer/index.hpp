#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

#include "../../config.hpp"
#include "../../serialization/startpos/index.hpp"
#include "../../utils/ui/replacePracticeBarWithProgression.hpp"

class $modify(BlitzLevelInfoLayer, LevelInfoLayer)
{
    struct Fields
    {
        geode::CircleButtonSprite *m_startPosSprite = nullptr;
        std::optional<blitz::StartPosLevel> m_startposLevel;
        CCMenuItemSpriteExtra *m_startposBtn = nullptr;
        geode::async::TaskHolder<geode::utils::web::WebResponse> m_listener;
    };

private:
    void loadStartPosLevel();
    void onOpenStartPos(cocos2d::CCObject *sender);

public:
    bool init(GJGameLevel *level, bool challenge);
};
