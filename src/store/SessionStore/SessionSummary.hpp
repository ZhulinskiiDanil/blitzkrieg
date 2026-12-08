#pragma once

#include <vector>

#include "SessionAttempt.hpp"

namespace blitz
{
// Totals of a list of attempts for the summary chips of the Session tab
struct SessionSummary
{
  int attempts = 0;
  // Stats went to some run
  int counted = 0;
  // A run was passed, stage closes included
  int passed = 0;
  float timePlayed = 0.f;
};

bool isCountedOutcome(AttemptOutcome outcome);
bool isPassedOutcome(AttemptOutcome outcome);

SessionSummary summarizeAttempts(std::vector<SessionAttempt const *> const &attempts);

} // namespace blitz
