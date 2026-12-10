#pragma once

#include <vector>

#include "../../serialization/profile/Range.hpp"

namespace blitz
{
// Geometry of a single attempt [start, end] against stage ranges.
// Used by GlobalStore::checkRun to decide which range an attempt belongs to.
struct RunWindow
{
  static constexpr float eps = 0.01f;

  // How far apart an attempt start and a range start may be and still be the same point.
  // The player spawns a little behind the start position: in 2.2091 the attempt from
  // a start position at 30.73% starts at 30.72%, more than eps below the range
  static constexpr float startTolerance = 0.1f;

  // The range begins at the attempt start or before it
  bool startsAtOrBelow(Range const *range) const;

  float start = 0.f;
  float end = 0.f;

  float overlap(Range const *range) const;
  float coverage(Range const *range) const;

  bool touches(Range const *range) const;
  bool passes(Range const *range) const;

  bool isBetterPassable(
      Range const *candidate,
      Range const *current,
      bool checked) const;

  bool isBetterCoverage(
      Range const *candidate,
      Range const *current,
      bool checked) const;

  // The range whose start is the nearest at or below the attempt start wins.
  // Ranges that start after the attempt start are a fallback, nearest first.
  bool isBetterNearestStart(
      Range const *candidate,
      Range const *current,
      bool checked) const;

  // Picks the range that receives this attempt's stats.
  // By default it is the range that starts nearest below the attempt start.
  // With `useCoverage` passable ranges win first; otherwise the best covered one is used.
  // `rule` receives a short description of the rule that matched.
  Range *selectStatsRange(
      std::vector<Range *> const &candidates,
      bool checked,
      bool useCoverage,
      const char *&rule) const;
};

} // namespace blitz
