#include "../GlobalStore.hpp"
#include "RunAssignment.hpp"
#include "RunWindow.hpp"
#include "../../utils/debugLog.hpp"
#include "../../utils/getMetaInfoFromStages.hpp"
#include "../../utils/dateKey.hpp"
#include "../Settings.hpp"

namespace blitz
{
using namespace geode::prelude;

namespace
{
  // 45.00-62.00%
  std::string formatRange(Range const *range)
  {
    return fmt::format("{:.2f}-{:.2f}%", range->from, range->to);
  }

  struct OpenStage
  {
    Stage *stage = nullptr;
    // The same numbering as the Stage Browser, -1 when the stage is not considered
    int consideredIndex = -1;
  };

  // Attempts always go to the first stage that still has an open range
  OpenStage findOpenStage(std::vector<Stage> &stages)
  {
    int consideredIndex = 0;

    for (auto &stage : stages)
    {
      const bool considered = isStageConsidered(stage);

      if (!isStageDeepChecked(stage))
        return {&stage, considered ? consideredIndex : -1};

      if (considered)
        ++consideredIndex;
    }

    return {};
  }

  // Why this range, in words
  std::string describeSelection(
      RunAssignment const &assignment,
      RunWindow const &run,
      bool useCoverage)
  {
    auto const *range = assignment.range;

    if (!useCoverage)
    {
      if (assignment.candidates.size() == 1)
        return "the only touched run";

      if (range->from <= run.start + RunWindow::eps)
        return fmt::format(
            "it starts nearest below the attempt start ({:.2f}%)",
            run.start);

      return fmt::format(
          "no run starts below {:.2f}%, this one starts nearest above",
          run.start);
    }

    if (assignment.passableInPool == 1)
      return "the only run it passes";

    if (assignment.passableInPool > 1)
      return fmt::format(
          "of {} runs it passes, this one starts nearest to {:.2f}%",
          assignment.passableInPool,
          run.start);

    if (assignment.candidates.size() == 1)
      return fmt::format(
          "the only touched run, covered by {:.0f}%",
          run.coverage(range) * 100.f);

    return fmt::format(
        "it passes none, this one is covered the most ({:.0f}%)",
        run.coverage(range) * 100.f);
  }

  // Copies the assignment into the session log entry, with a readable reason
  void fillReport(
      SessionAttempt &report,
      RunAssignment const &assignment,
      RunWindow const &run,
      bool useCoverage)
  {
    auto const *range = assignment.range;

    for (auto const &candidate : assignment.candidates)
    {
      report.candidates.push_back({
          .rangeId = candidate.range->id,
          .from = candidate.range->from,
          .to = candidate.range->to,
          .overlap = candidate.overlap,
          .coverage = candidate.coverage,
          .checked = candidate.checked,
          .passable = candidate.passable,
          .selected = candidate.range == range,
      });
    }

    if (!range)
    {
      report.outcome = AttemptOutcome::Dropped;
      report.reason = assignment.candidates.empty()
                          ? fmt::format(
                                "No run of the open stage was touched by {:.2f}-{:.2f}%, later stages are not checked",
                                run.start,
                                run.end)
                          : "Runs were touched, but none could take the attempt";
      return;
    }

    report.pool = assignment.fromChecked
                      ? "already checked touched ranges"
                      : "unchecked touched ranges";
    report.rule = assignment.rule;
    report.rangeId = range->id;
    report.rangeFrom = range->from;
    report.rangeTo = range->to;
    report.newBest = assignment.newBest;
    report.attemptNumber = range->attempts;

    const auto why = describeSelection(assignment, run, useCoverage);

    switch (assignment.result)
    {
    case AssignmentResult::CountedChecked:
      report.outcome = AttemptOutcome::CountedChecked;
      report.reason = fmt::format(
          "Every touched run is already done, {} {}: {}",
          assignment.passed ? "passed" : "stats went to",
          formatRange(range),
          why);
      break;
    case AssignmentResult::RunPassed:
      report.outcome = AttemptOutcome::RunPassed;
      report.reason = fmt::format("Passed {}: {}", formatRange(range), why);
      break;
    default:
      report.outcome = AttemptOutcome::Counted;
      report.reason = fmt::format(
          "Counted to {}, not passed: {}",
          formatRange(range),
          why);
      break;
    }
  }

  // The debug log is the session log entry, written out
  void logReport(unsigned long long runLogId, SessionAttempt const &report)
  {
    if (!isDebugMode())
      return;

    for (auto const &candidate : report.candidates)
    {
      log::info(
          "[Run #{}][RANGE {:.2f}-{:.2f}] checked={}, passable={}, overlap={:.2f}, coverage={:.1f}%{}",
          runLogId,
          candidate.from,
          candidate.to,
          candidate.checked,
          candidate.passable,
          candidate.overlap,
          candidate.coverage * 100.f,
          candidate.selected ? " <- selected" : "");
    }

    log::info(
        "[Run #{}][RESULT] {}, stage={}, pool='{}', rule='{}', attempt={}, newBest={}: {}",
        runLogId,
        getAttemptOutcomeName(report.outcome),
        report.stageIndex,
        report.pool,
        report.rule,
        report.attemptNumber,
        report.newBest,
        report.reason);
  }
}

void GlobalStore::setRunStart(float val)
{
  if (val >= 0 && val <= 100)
    runStart = val;
}

void GlobalStore::setRunEnd(float val)
{
  if (val >= 0 && val <= 100)
    runEnd = val;
}

void GlobalStore::resetRun()
{
  runStart = 0.f;
  runEnd = 0.f;
}

int GlobalStore::checkRun(
    std::string const &profileId,
    float timePlayed,
    SessionAttempt *report)
{
  // A single id shared by all logs produced for one checkRun call.
  // checkRun is expected to run on the game's main thread.
  static unsigned long long nextRunLogId = 0;
  const unsigned long long runLogId = ++nextRunLogId;

  // The session log entry is always filled, the debug log is built from it
  SessionAttempt localReport;

  if (!report)
    report = &localReport;

  const RunWindow run{runStart, runEnd};

  debugLog::info(
      "[Run #{}][START] profile='{}', run={:.2f}-{:.2f}, timePlayed={:.2f}",
      runLogId,
      profileId,
      run.start,
      run.end,
      timePlayed);

  auto *currentProfile = getProfileById(profileId);

  if (!currentProfile)
  {
    log::error(
        "[Run #{}][DROP] Profile '{}' was not found; the attempt cannot be assigned",
        runLogId,
        profileId);

    report->outcome = AttemptOutcome::Dropped;
    report->reason = "The profile was not found";

    return -1;
  }

  const auto now = std::time(nullptr);

  // ! --- Today in the history, every checked attempt counts --- !
  auto &today = currentProfile->data.history[getDateKey(now)];
  today.attempts++;
  today.timePlayed += timePlayed;

  if (run.start <= RunWindow::eps)
    today.bestFromZero = std::max(today.bestFromZero, run.end);

  // ! --- Pick the range and count the attempt into it --- !
  const auto open = findOpenStage(currentProfile->data.stages);

  Range *closedRange = nullptr;
  bool isStageClosed = false;

  if (!open.stage)
  {
    report->outcome = AttemptOutcome::Dropped;
    report->reason = "Every stage is already completed";
  }
  else
  {
    const bool useCoverage = settings::isCoverageRunAssignmentEnabled();

    auto assignment = selectRange(*open.stage, run, useCoverage);
    applyAttempt(assignment, run, timePlayed, now);

    report->stageIndex = open.consideredIndex;
    fillReport(*report, assignment, run, useCoverage);

    if (assignment.result == AssignmentResult::RunPassed)
    {
      closedRange = assignment.range;
      today.runsPassed++;

      if (!settings::areRunNotificationsDisabled())
      {
        geode::Notification::create(
            fmt::format(
                "Passed {:.2f}-{:.2f} run",
                closedRange->from,
                closedRange->to),
            geode::NotificationIcon::Success,
            geode::NOTIFICATION_DEFAULT_TIME)
            ->show();
      }
    }

    // ! --- The stage closes with its last open range --- !
    if (isStageCompleted(*open.stage))
    {
      open.stage->checked = true;
      isStageClosed = true;
      today.stagesClosed++;

      if (closedRange)
      {
        report->outcome = AttemptOutcome::StageClosed;
        report->reason += ", it was the last open run of the stage";
      }
    }
  }

  logReport(runLogId, *report);

  if (closedRange)
  {
    RunClosedEvent().send(
        runStart,
        runEnd,
        currentProfile,
        closedRange,
        isStageClosed
            ? open.stage
            : nullptr);
  }

  saveProfile(*currentProfile);

  // 1 a stage was closed, 0 a range was passed, -1 nothing new was completed
  if (closedRange)
    return isStageClosed ? 1 : 0;

  return -1;
}

} // namespace blitz
