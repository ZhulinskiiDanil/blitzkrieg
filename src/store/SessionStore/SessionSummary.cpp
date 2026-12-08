#include "SessionSummary.hpp"

#include <algorithm>

namespace blitz
{
bool isCountedOutcome(AttemptOutcome outcome)
{
  return outcome == AttemptOutcome::Counted ||
         outcome == AttemptOutcome::CountedChecked ||
         outcome == AttemptOutcome::RunPassed ||
         outcome == AttemptOutcome::StageClosed;
}

bool isPassedOutcome(AttemptOutcome outcome)
{
  return outcome == AttemptOutcome::RunPassed ||
         outcome == AttemptOutcome::StageClosed;
}

SessionSummary summarizeAttempts(std::vector<SessionAttempt const *> const &attempts)
{
  SessionSummary summary;
  summary.attempts = static_cast<int>(attempts.size());

  for (auto const *attempt : attempts)
  {
    if (isCountedOutcome(attempt->outcome))
      summary.counted++;

    if (isPassedOutcome(attempt->outcome))
      summary.passed++;

    summary.timePlayed += std::max(0.f, attempt->duration);
  }

  return summary;
}

} // namespace blitz
