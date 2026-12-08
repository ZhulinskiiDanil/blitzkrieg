#include <Geode/modify/PauseLayer.hpp>
#include <Geode/loader/Event.hpp>

#include "../../popups/BlitzkriegPopup/index.hpp"

#include "../../utils/ui/replacePracticeBarWithProgression.hpp"
#include "../../serialization/profile/index.hpp"
#include "../../store/GlobalStore.hpp"

class $modify(BlitzPauseLayer, PauseLayer)
{
    struct Fields
    {
        geode::ListenerHandle m_listener;
    };

private:
    void onPopup();

public:
    void customSetup();
    void onQuit(cocos2d::CCObject *);
};
