#include "replacePracticeBarWithProgression.hpp"

#include <algorithm>

namespace blitz
{
namespace
{
  const char *BAR_SPRITE = "GJ_progressBar_001.png";

  // How far the Blitzkrieg bar sits under the bar of the game.
  // The game bar is at the screen center + 55, the pause buttons are at the center - 30,
  // the practice bar of the legacy layout was 25 lower than this one
  constexpr float PAUSE_BAR_OFFSET = 27.f;

  struct BarColors
  {
    ccColor3B stages;
    ccColor3B ranges;
    ccColor3B divisions;
    GLubyte divisionsOpacity;
  };

  BarColors readColors()
  {
    auto *mod = Mod::get();

    return {
        mod->getSettingValue<ccColor3B>("practice-bar-stages-fill-color"),
        mod->getSettingValue<ccColor3B>("practice-bar-ranges-fill-color"),
        mod->getSettingValue<ccColor3B>("practice-bar-divisions-color"),
        static_cast<GLubyte>(mod->getSettingValue<float>("practice-bar-divisions-transparency") * 255),
    };
  }

  // Null when the bar is turned off or the level has no profile
  Profile *getProfileForBar(std::string const &levelId)
  {
    if (!Mod::get()->getSettingValue<bool>("replace-practice-bar-with-blitzkrieg"))
      return nullptr;

    return GlobalStore::get()->getProfileByLevel(levelId);
  }

  std::string formatProgress(StageMetaInfo const &metaInfo)
  {
    const bool allStagesCompleted =
        metaInfo.total > 0 &&
        metaInfo.completed >= metaInfo.total;

    if (allStagesCompleted)
    {
      return fmt::format(
          "Stage {}/{}",
          metaInfo.total,
          metaInfo.total);
    }

    return fmt::format(
        "Stage {}/{} Runs {}/{}",
        std::max(metaInfo.completed + 1, 1),
        metaInfo.total,
        metaInfo.currStageCompletedRanges,
        metaInfo.currStageTotalRanges);
  }

  // Turns the fill of a progress bar into the stages progress and adds
  // the runs of the current stage and the stage dividers to the bar
  void drawProgression(CCNode *bar, CCSprite *stagesFill, StageMetaInfo const &metaInfo)
  {
    if (metaInfo.total <= 0)
    {
      stagesFill->setVisible(false);
      return;
    }

    const auto colors = readColors();
    const float barWidth = bar->getContentWidth();
    const float barHeight = bar->getContentHeight();
    const float stageWidth = barWidth / metaInfo.total;

    // ! Stages progression
    const float stagesWidth = stageWidth * std::clamp(metaInfo.completed, 0, metaInfo.total);

    stagesFill->setContentWidth(stagesWidth);
    stagesFill->setTextureRect({0, 0, stagesWidth, barHeight});
    stagesFill->setColor(colors.stages);
    stagesFill->setZOrder(1);

    // ! Ranges progression
    const float rangesRatio =
        metaInfo.currStageCompletedRanges > 0 && metaInfo.currStageTotalRanges > 0
            ? static_cast<float>(metaInfo.currStageCompletedRanges) / metaInfo.currStageTotalRanges
            : 0.f;
    const float rangesWidth = std::min(barWidth, stagesWidth + stageWidth * rangesRatio);

    auto rangesFill = CCSprite::create(BAR_SPRITE);
    rangesFill->setAnchorPoint({0, .5f});
    rangesFill->setPosition(stagesFill->getPosition());
    rangesFill->setScaleX(stagesFill->getScaleX());
    rangesFill->setScaleY(stagesFill->getScaleY());
    rangesFill->setTextureRect({0, 0, rangesWidth, barHeight});
    rangesFill->setColor(colors.ranges);
    rangesFill->setZOrder(0);

    bar->addChild(rangesFill);

    for (int i = 0; i < metaInfo.total - 1; i++)
    {
      auto line = CCLayerColor::create(
          {colors.divisions.r, colors.divisions.g, colors.divisions.b, colors.divisionsOpacity},
          2,
          barHeight);
      line->setScaleY(stagesFill->getScaleY());
      line->setPositionX(stageWidth * (i + 1));
      line->setZOrder(2);

      bar->addChild(line);
    }
  }
}

void replacePracticeBarWithProgression(
    std::string levelId, CCNode *practiceModeBar, CCNode *_practiceModeLabel, CCNode *_practiceModePercentage)
{
  auto *currentProfile = getProfileForBar(levelId);

  if (!currentProfile)
    return;

  auto practiceModeLabel = typeinfo_cast<CCLabelBMFont *>(_practiceModeLabel);
  auto practiceModePercentage = typeinfo_cast<CCLabelBMFont *>(_practiceModePercentage);

  if (!practiceModeBar || !practiceModeLabel || !practiceModePercentage)
    return;

  const auto metaInfo = getMetaInfoFromStages(currentProfile->data.stages);

  practiceModeLabel->setString("Blitzkrieg progression");
  practiceModePercentage->setString(formatProgress(metaInfo).c_str());
  practiceModePercentage->setScale(practiceModePercentage->getScale() * .75f);

  if (auto stagesFill = typeinfo_cast<CCSprite *>(practiceModeBar->getChildByIndex(0)))
    drawProgression(practiceModeBar, stagesFill, metaInfo);
}

void addProgressionBarToPause(std::string levelId, CCNode *gameBar)
{
  auto *currentProfile = getProfileForBar(levelId);

  if (!currentProfile || !gameBar || !gameBar->getParent())
    return;

  const auto metaInfo = getMetaInfoFromStages(currentProfile->data.stages);

  // ! --- The bar itself, a copy of the look of the bar of the game --- !
  auto bar = CCSprite::create(BAR_SPRITE);

  if (!bar)
    return;

  if (auto *gameBarSprite = typeinfo_cast<CCSprite *>(gameBar))
  {
    bar->setColor(gameBarSprite->getColor());
    bar->setOpacity(gameBarSprite->getOpacity());
  }
  else
  {
    bar->setColor({0, 0, 0});
    bar->setOpacity(125);
  }

  bar->setScaleX(gameBar->getScaleX());
  bar->setScaleY(gameBar->getScaleY());
  bar->setPosition(gameBar->getPosition() - CCPoint{0.f, PAUSE_BAR_OFFSET * gameBar->getScaleY()});
  bar->setID("progression-bar"_spr);

  const float barWidth = bar->getContentWidth();
  const float barHeight = bar->getContentHeight();

  // ! --- Stages fill, placed the way the game places its own fill --- !
  auto stagesFill = CCSprite::create(BAR_SPRITE);
  stagesFill->setAnchorPoint({0, .5f});

  CCSprite *gameFill = nullptr;

  for (auto *child : CCArrayExt<CCNode *>(gameBar->getChildren()))
  {
    if ((gameFill = typeinfo_cast<CCSprite *>(child)))
      break;
  }

  if (gameFill)
  {
    stagesFill->setScaleX(gameFill->getScaleX());
    stagesFill->setScaleY(gameFill->getScaleY());
    stagesFill->setPosition(gameFill->getPosition());
  }
  else
  {
    stagesFill->setScaleX(.992f);
    stagesFill->setScaleY(.86f);
    stagesFill->setPosition({barWidth * (1.f - .992f) / 2, barHeight / 2});
  }

  bar->addChild(stagesFill);
  drawProgression(bar, stagesFill, metaInfo);

  // ! --- Text on the bar: there is no room for a title above it --- !
  auto title = CCLabelBMFont::create("Blitzkrieg", "bigFont.fnt");
  title->setScale(.3f);
  title->setOpacity(200);
  title->setAnchorPoint({0.f, .5f});
  title->setPosition({8.f, barHeight / 2 + 1.f});
  title->setID("progression-title"_spr);
  bar->addChild(title, 3);

  auto progress = CCLabelBMFont::create(formatProgress(metaInfo).c_str(), "bigFont.fnt");
  progress->setScale(.375f);
  progress->setPosition({barWidth / 2, barHeight / 2 + 1.f});
  progress->setID("progression-label"_spr);
  bar->addChild(progress, 3);

  gameBar->getParent()->addChild(bar, gameBar->getZOrder());
}

} // namespace blitz
