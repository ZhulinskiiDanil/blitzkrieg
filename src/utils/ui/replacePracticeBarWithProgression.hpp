#include <Geode/modify/LevelInfoLayer.hpp>

#include <cmath>
#include <string>
#include <cvolton.level-id-api/include/EditorIDs.hpp>

#include "../getMetaInfoFromStages.hpp"
#include "../../store/GlobalStore.hpp"
#include "../../serialization/profile/index.hpp"

namespace blitz
{
using namespace geode::prelude;

// Turns the practice bar of the game into the Blitzkrieg progression:
// the level page, and the pause menu with the legacy progress bars
void replacePracticeBarWithProgression(std::string levelId, CCNode *practiceModeBar, CCNode *practiceModeLabel, CCNode *practiceModePercentage);

// Since 2.2091 the pause menu has a single bar for the current mode and no practice bar.
// Adds a Blitzkrieg bar of its own under that bar, `gameBar`
void addProgressionBarToPause(std::string levelId, CCNode *gameBar);

} // namespace blitz
