#pragma once

#include <string>
#include <Geode/Geode.hpp>
#include <cvolton.level-id-api/include/EditorIDs.hpp>

#include "../../events/ProfilesChangedEvent.hpp"

#include "../../store/GlobalStore.hpp"
#include "../../utils/generateProfile.hpp"
#include "../../utils/mergeProfiles.hpp"
#include "../../utils/findStartposesFromCurrentLevel.hpp"

#include "../../ui/ToggablePercentagesList.hpp"

namespace blitz
{
using namespace geode::prelude;

class CreateProfilePopup : public geode::Popup
{
private:
  GJGameLevel *m_level = nullptr;

  ListBorders *m_border = nullptr;
  CCMenu *m_bottomButtonMenu = nullptr;
  CCMenu *m_checkboxesMenu = nullptr;
  TextInput *m_input = nullptr;
  CCLayer *m_lists;
  ToggablePercentagesList *m_percentagesList = nullptr;

  std::vector<float> m_2_1_percentages = {};
  std::vector<float> m_2_2_percentages = {};

  CCMenuItemToggler *m_percentagesCheckbox = nullptr;
  bool m_2_1_percentagesChecked = true;

  CCMenuItemToggler *m_useCheckbox = nullptr;
  bool m_useChecked = false;

  CCMenuItemToggler *m_pinCheckbox = nullptr;
  bool m_pinChecked = false;

  ScrollLayer *m_startposEditScroll;

  void onCreateProfile(CCObject *);
  void onTogglePercentages(CCObject *);
  void onToggleUse(CCObject *);
  void onTogglePin(CCObject *);
  void onToggleStartpos(CCObject *);
  void onContinue(CCLabelBMFont *label, CCMenuItemSpriteExtra *btn);

  void findStartPoses();

  bool init(GJGameLevel *);
  // void update(float delta);

public:
  static CreateProfilePopup *create(GJGameLevel *);
};

} // namespace blitz
