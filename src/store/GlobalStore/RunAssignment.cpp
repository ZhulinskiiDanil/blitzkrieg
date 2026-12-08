#include "RunAssignment.hpp"

#include <algorithm>
#include <cmath>

namespace blitz
{
RunAssignment selectRange(
    Stage &stage,
    RunWindow const &run,
    bool useCoverage)
{
  RunAssignment assignment;

  std::vector<Range *> touched;
  std::vector<Range *> unchecked;

  for (auto &range : stage.ranges)
  {
    if (!range.consider || !run.touches(&range))
      continue;

    touched.push_back(&range);

    if (!range.checked)
      unchecked.push_back(&range);

    assignment.candidates.push_back({
        .range = &range,
        .overlap = run.overlap(&range),
        .coverage = run.coverage(&range),
        .checked = range.checked,
        .passable = run.passes(&range),
    });
  }

  if (touched.empty())
    return assignment;

  assignment.fromChecked = unchecked.empty();

  auto const &pool = assignment.fromChecked ? touched : unchecked;

  for (auto *range : pool)
  {
    if (run.passes(range))
      ++assignment.passableInPool;
  }

  const char *rule = nullptr;

  assignment.range = run.selectStatsRange(
      pool,
      assignment.fromChecked,
      useCoverage,
      rule);

  assignment.rule = rule ? rule : "";

  return assignment;
}

void applyAttempt(
    RunAssignment &assignment,
    RunWindow const &run,
    float timePlayed,
    std::time_t now)
{
  auto *range = assignment.range;

  if (!range)
  {
    assignment.result = AssignmentResult::Dropped;
    return;
  }

  range->attempts++;
  range->timePlayed += timePlayed;

  // ! --- Best run, the longest one --- !
  const float runLength = std::abs(run.end - run.start);
  const float bestLength = std::abs(range->bestRunFrom - range->bestRunTo);

  if (bestLength < runLength)
  {
    range->bestRunFrom = run.start;
    range->bestRunTo = run.end;
    assignment.newBest = true;
  }

  assignment.passed = run.passes(range);

  // ! --- A range that was already done only counts another pass --- !
  if (range->checked)
  {
    if (assignment.passed)
      range->completionCounter++;

    assignment.result = AssignmentResult::CountedChecked;
    return;
  }

  if (!assignment.passed)
  {
    assignment.result = AssignmentResult::Counted;
    return;
  }

  // ! --- First clear --- !
  range->checked = true;

  range->firstRunFrom = run.start;
  range->firstRunTo = run.end;

  range->completedAt = now;
  range->attemptsToComplete = range->attempts;
  range->completionCounter++;

  assignment.result = AssignmentResult::RunPassed;
}

bool isStageCompleted(Stage const &stage)
{
  return std::all_of(
      stage.ranges.begin(),
      stage.ranges.end(),
      [](Range const &range)
      {
        return range.checked || !range.consider;
      });
}

} // namespace blitz
