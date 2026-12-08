#pragma once

#include <Geode/Geode.hpp>
#include <Geode/loader/Event.hpp>
#include <fmt/core.h>

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "../../../../ui/Include.hpp"
#include "../../../../ui/RectNode.hpp"
#include "../../../../events/StagesChangedEvent.hpp"
#include "../../../../events/StageRangesChangedEvent.hpp"
#include "../../../../events/UpdateScrollLayoutEvent.hpp"
#include "../../../../store/GlobalStore.hpp"
#include "../../../../serialization/profile/index.hpp"
#include "../../../../utils/getFirstUncheckedStage.hpp"
#include "../../../../utils/formatTimePlayed.hpp"
#include "../../../../helpers/CustomActions.hpp"

#include "MetaTable.hpp"

namespace blitz
{
using namespace geode::prelude;

class StageRangeCell : public CCLayer
{
private:
  CCSize m_size;

  RectNode *m_lineBg = nullptr;
  RectNode *m_bestRunLineBg = nullptr;
  RectNode *m_midBg = nullptr;
  RectNode *m_mid = nullptr;

  UILabel *m_rangeLabel = nullptr;
  CCLabelBMFont *m_statusLabel = nullptr;

  CCLayer *m_content = nullptr;
  CCLayer *m_head = nullptr;

  CCMenu *m_expandBtnMenu = nullptr;
  CCMenuItemToggler *m_checkbox = nullptr;
  CCScale9Sprite *m_background = nullptr;
  MetaTable *m_table = nullptr;

  GJGameLevel *m_level = nullptr;
  Range *m_range = nullptr;

  std::string m_id;
  float m_from = 0.f;
  float m_to = 0.f;

  bool m_checked = false;
  bool m_disabled = false;
  bool m_isCurrent = false;
  bool m_isExpanded = false;

  // Height of the content alone
  float m_naturalHeight = 0.f;
  // The card is at least this tall: a short card stretches to the height of its row
  float m_minHeight = 0.f;

  void onToggle(CCObject *sender);
  void onExpand(CCObject *);

  // Writes the new state to the profile and notifies the list
  void applyChecked(bool checked);

  void updateTextColors();
  void updateStatusBadge();
  void updateMetaContent();
  void updateMetaTable();
  void updateExpandButton();
  void updateTexture();
  void updateLayoutWrapper(bool isInitialRender = false);

  void onFinishExpandAnimation();
  void onFinishTableAnimation();

public:
  // expanded overrides the "expand-progress-by-default" setting
  static StageRangeCell *create(
      Range *range,
      GJGameLevel *level,
      const CCSize &cellSize,
      std::optional<bool> expanded = std::nullopt);

  std::function<void(StageRangeCell *target, bool expanded)> onExpandChanged;

  bool init(
      Range *range,
      GJGameLevel *level,
      const CCSize &cellSize,
      std::optional<bool> expanded);

  void setExpanded(bool expanded, bool triggerCallback = false);
  void setDisabled(bool disabled);
  // Pulses the background twice, draws the eye to the cell
  void flash(float delay = 0.f);

  bool isDisabled() const { return m_disabled; }
  bool isChecked() const { return m_checked; }
  bool isExpanded() const { return m_isExpanded; }

  // What the card needs for its own content, without the stretch
  float getNaturalHeight() const { return m_naturalHeight; }
  // The background fills the height, the content stays at the top
  void setMinHeight(float height, bool animated);
  std::string const &getRangeId() const { return m_id; }
};

} // namespace blitz
