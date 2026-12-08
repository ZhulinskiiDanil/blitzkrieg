#pragma once

#include <ctime>
#include <vector>

#include "RunWindow.hpp"
#include "../../serialization/profile/Stage.hpp"

namespace blitz
{
// Where one attempt goes inside a stage. Plain data and plain rules:
// no game, no settings, no saving, so it can be tested on its own.

enum class AssignmentResult
{
  // No range of the stage was touched
  Dropped,
  // Stats went to an open range, it was not passed
  Counted,
  // Every touched range was done, stats went to one of them
  CountedChecked,
  // An open range was passed and closed
  RunPassed
};

// A range the attempt touched, as it was before the attempt was counted
struct AssignmentCandidate
{
  Range *range = nullptr;
  float overlap = 0.f;
  float coverage = 0.f;
  bool checked = false;
  bool passable = false;
};

struct RunAssignment
{
  AssignmentResult result = AssignmentResult::Dropped;

  // The range that receives the attempt, null when it was dropped
  Range *range = nullptr;

  // Every touched considered range, in the order of the stage
  std::vector<AssignmentCandidate> candidates;

  // True when every touched range was already checked, so the pick was among them
  bool fromChecked = false;
  // How many ranges of the pool the attempt passes completely
  int passableInPool = 0;
  // The rule of RunWindow::selectStatsRange that matched
  const char *rule = "";

  // Filled by applyAttempt
  bool passed = false;
  bool newBest = false;
};

// Picks the range of the stage that receives the attempt. Nothing is changed.
// Unchecked touched ranges are the pool, checked ones only when there are no others.
RunAssignment selectRange(
    Stage &stage,
    RunWindow const &run,
    bool useCoverage);

// Counts the attempt into the picked range: attempts, playtime, best run,
// and the pass with its first clear data. Sets the result of the assignment.
void applyAttempt(
    RunAssignment &assignment,
    RunWindow const &run,
    float timePlayed,
    std::time_t now);

// True when every considered range of the stage is checked
bool isStageCompleted(Stage const &stage);

} // namespace blitz
