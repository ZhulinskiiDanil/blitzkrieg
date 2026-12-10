// Tests of where an attempt goes: RunWindow and RunAssignment.
// No framework: every CHECK that fails prints its line, the exit code is the number of failures.

#include <cmath>
#include <cstdio>
#include <ctime>
#include <initializer_list>
#include <string>
#include <vector>

#include "store/GlobalStore/RunAssignment.hpp"
#include "store/GlobalStore/RunWindow.hpp"

using namespace blitz;

namespace
{
  int failures = 0;
  int checks = 0;

  void check(bool ok, const char *expression, int line)
  {
    ++checks;

    if (ok)
      return;

    ++failures;
    std::printf("  FAILED line %d: %s\n", line, expression);
  }

#define CHECK(expression) check((expression), #expression, __LINE__)

  bool almostEqual(float a, float b)
  {
    return std::fabs(a - b) < 0.0001f;
  }

  struct RangeSpec
  {
    float from;
    float to;
    bool checked = false;
    bool consider = true;
  };

  // Ranges get the id "from-to", the way they read in the examples
  Stage makeStage(std::initializer_list<RangeSpec> specs)
  {
    Stage stage;
    stage.stage = 1;

    for (auto const &spec : specs)
    {
      Range range;
      range.id = std::to_string(static_cast<int>(spec.from)) + "-" + std::to_string(static_cast<int>(spec.to));
      range.from = spec.from;
      range.to = spec.to;
      range.checked = spec.checked;
      range.consider = spec.consider;

      // A range that was done before has its first clear on record
      if (spec.checked)
      {
        range.completedAt = 1000;
        range.completionCounter = 1;
        range.attempts = 5;
        range.attemptsToComplete = 5;
      }

      stage.ranges.push_back(range);
    }

    return stage;
  }

  std::string idOf(RunAssignment const &assignment)
  {
    return assignment.range ? assignment.range->id : "none";
  }

  Range const &find(Stage const &stage, std::string const &id)
  {
    for (auto const &range : stage.ranges)
    {
      if (range.id == id)
        return range;
    }

    static const Range missing;
    ++failures;
    std::printf("  FAILED: no range %s in the stage\n", id.c_str());
    return missing;
  }

  // One whole attempt: pick the range and count the attempt into it
  RunAssignment play(Stage &stage, float start, float end, bool useCoverage = false, float timePlayed = 1.f, std::time_t now = 2000)
  {
    const RunWindow run{start, end};

    auto assignment = selectRange(stage, run, useCoverage);
    applyAttempt(assignment, run, timePlayed, now);

    return assignment;
  }

  // ! --- RunWindow: geometry --- !

  void testGeometry()
  {
    Range range;
    range.from = 20.f;
    range.to = 40.f;

    const RunWindow inside{25.f, 30.f};
    CHECK(almostEqual(inside.overlap(&range), 5.f));
    CHECK(almostEqual(inside.coverage(&range), .25f));
    CHECK(inside.touches(&range));
    CHECK(!inside.passes(&range));

    const RunWindow whole{10.f, 50.f};
    CHECK(almostEqual(whole.overlap(&range), 20.f));
    CHECK(almostEqual(whole.coverage(&range), 1.f));
    CHECK(whole.passes(&range));

    const RunWindow exact{20.f, 40.f};
    CHECK(exact.passes(&range));

    // Ends right where the range begins: not touched
    const RunWindow before{0.f, 20.f};
    CHECK(almostEqual(before.overlap(&range), 0.f));
    CHECK(!before.touches(&range));

    const RunWindow after{40.f, 60.f};
    CHECK(!after.touches(&range));

    // Starts a little late, dies a little early
    const RunWindow late{20.5f, 40.f};
    CHECK(!late.passes(&range));

    const RunWindow early{20.f, 39.5f};
    CHECK(!early.passes(&range));

    // Float noise within eps does not break a pass
    const RunWindow noisy{20.005f, 39.995f};
    CHECK(noisy.passes(&range));

    // The player spawns a little behind or after the start position: still the same start
    const RunWindow spawnBehind{19.99f, 40.f};
    CHECK(spawnBehind.startsAtOrBelow(&range));
    CHECK(spawnBehind.passes(&range));

    const RunWindow spawnAfter{20.05f, 40.f};
    CHECK(spawnAfter.startsAtOrBelow(&range));
    CHECK(spawnAfter.passes(&range));

    // A real later start does not pass, a range that begins later is not at the start
    const RunWindow startedLater{20.2f, 40.f};
    CHECK(!startedLater.passes(&range));

    const RunWindow startedEarlier{19.8f, 40.f};
    CHECK(!startedEarlier.startsAtOrBelow(&range));

    // A range without length is never covered
    Range empty;
    empty.from = 30.f;
    empty.to = 30.f;
    CHECK(almostEqual(whole.coverage(&empty), 0.f));
    CHECK(!whole.touches(&empty));
  }

  // ! --- Default rule: nearest start below. The examples of the README --- !

  void testNearestStartBelow()
  {
    {
      // 13->40: going down from 13 the first start is 10
      auto stage = makeStage({{10, 30}, {20, 30}, {30, 40}});
      const auto result = play(stage, 13, 40);

      CHECK(idOf(result) == "10-30");
      CHECK(result.result == AssignmentResult::Counted);
      CHECK(!find(stage, "10-30").checked);
      CHECK(find(stage, "10-30").attempts == 1);
      CHECK(find(stage, "20-30").attempts == 0);
      CHECK(find(stage, "30-40").attempts == 0);
      CHECK(std::string(result.rule) == "nearest start below");
    }

    {
      auto stage = makeStage({{10, 30}, {20, 30}, {30, 40}});
      const auto result = play(stage, 20, 40);

      CHECK(idOf(result) == "20-30");
      CHECK(result.result == AssignmentResult::RunPassed);
      CHECK(find(stage, "20-30").checked);
      // Only one range gets the attempt, 30-40 was passed too but stays open
      CHECK(!find(stage, "30-40").checked);
      CHECK(find(stage, "30-40").attempts == 0);
    }

    {
      auto stage = makeStage({{30, 50}, {50, 70}});
      const auto result = play(stage, 40, 60);

      CHECK(idOf(result) == "30-50");
      CHECK(result.result == AssignmentResult::Counted);
    }

    {
      // The done range is skipped, nothing open starts below 65: the nearest above
      auto stage = makeStage({{50, 70, true}, {70, 85}, {85, 100}});
      const auto result = play(stage, 65, 100);

      CHECK(idOf(result) == "70-85");
      CHECK(result.result == AssignmentResult::RunPassed);
      CHECK(!result.fromChecked);
      CHECK(find(stage, "50-70").attempts == 5);
      CHECK(!find(stage, "85-100").checked);
    }

    {
      auto stage = makeStage({{0, 20, true}, {20, 40, true}, {40, 60}, {60, 80}, {80, 100}});
      const auto result = play(stage, 0, 100);

      CHECK(idOf(result) == "40-60");
      CHECK(result.result == AssignmentResult::RunPassed);
      CHECK(result.candidates.size() == 5);
      CHECK(result.passableInPool == 3);
    }
  }

  void testNearestStartDetails()
  {
    {
      // A done range that starts nearer does not take the attempt while an open one is touched
      auto stage = makeStage({{20, 30, true}, {10, 30}, {30, 40}});
      const auto result = play(stage, 25, 40);

      CHECK(idOf(result) == "10-30");
      CHECK(result.result == AssignmentResult::Counted);
    }

    {
      // Ranges turned off with "consider" do not exist for the attempt
      auto stage = makeStage({{10, 30, false, false}, {20, 30}});
      const auto result = play(stage, 13, 40);

      CHECK(idOf(result) == "20-30");
      CHECK(result.candidates.size() == 1);
      CHECK(find(stage, "10-30").attempts == 0);
    }

    {
      // Same start, both passed: the smaller one
      auto stage = makeStage({{10, 30}, {10, 20}});
      CHECK(idOf(play(stage, 10, 40)) == "10-20");
    }

    {
      // Same start, only one is passed: that one, even though it is not the smaller
      auto stage = makeStage({{10, 15, true}, {10, 30}, {10, 20}});
      const auto result = play(stage, 10, 25);

      CHECK(idOf(result) == "10-20");
      CHECK(result.result == AssignmentResult::RunPassed);
    }

    {
      // Same start, none passed: the smaller one
      auto stage = makeStage({{10, 30}, {10, 20}});
      const auto result = play(stage, 10, 15);

      CHECK(idOf(result) == "10-20");
      CHECK(result.result == AssignmentResult::Counted);
    }

    {
      // Order of the ranges in the stage does not matter
      auto stage = makeStage({{30, 40}, {20, 30}, {10, 30}});
      CHECK(idOf(play(stage, 13, 40)) == "10-30");
    }
  }

  // ! --- Optional rule: coverage --- !

  void testCoverage()
  {
    {
      // A range the attempt passes wins, the one that starts nearest
      auto stage = makeStage({{10, 30}, {20, 30}, {30, 40}});
      const auto result = play(stage, 13, 40, true);

      CHECK(idOf(result) == "20-30");
      CHECK(result.result == AssignmentResult::RunPassed);
      CHECK(std::string(result.rule) == "passable/nearest start");
      CHECK(result.passableInPool == 2);
    }

    {
      // Nothing is passed: the best covered range, a tie goes to the nearest start
      auto stage = makeStage({{10, 30}, {20, 35}, {25, 40}});
      const auto result = play(stage, 25, 28, true);

      CHECK(idOf(result) == "25-40");
      CHECK(result.result == AssignmentResult::Counted);
      CHECK(std::string(result.rule) == "best coverage");
    }

    {
      // The same attempt without the setting goes down to the first start
      auto stage = makeStage({{10, 30}, {20, 35}, {25, 40}});
      CHECK(idOf(play(stage, 25, 28, false)) == "25-40");

      auto other = makeStage({{10, 30}, {20, 35}, {25, 40}});
      CHECK(idOf(play(other, 24, 28, false)) == "20-35");
    }

    {
      // Covered 50% of 40-60 and 25% of 20-60
      auto stage = makeStage({{20, 60}, {40, 60}});
      CHECK(idOf(play(stage, 45, 55, true)) == "40-60");
    }
  }

  // ! --- Nothing touched --- !

  void testDropped()
  {
    {
      auto stage = makeStage({{10, 30}});
      const auto result = play(stage, 0, 5);

      CHECK(result.result == AssignmentResult::Dropped);
      CHECK(result.range == nullptr);
      CHECK(result.candidates.empty());
      CHECK(find(stage, "10-30").attempts == 0);
      CHECK(almostEqual(find(stage, "10-30").timePlayed, 0.f));
    }

    {
      // Died exactly at the start of the range
      auto stage = makeStage({{10, 30}});
      CHECK(play(stage, 0, 10).result == AssignmentResult::Dropped);
    }

    {
      // The only touched range is turned off
      auto stage = makeStage({{10, 30, false, false}});
      CHECK(play(stage, 10, 30).result == AssignmentResult::Dropped);
    }

    {
      Stage stage;
      CHECK(play(stage, 0, 100).result == AssignmentResult::Dropped);
      CHECK(play(stage, 0, 100, true).result == AssignmentResult::Dropped);
    }
  }

  // ! --- What an attempt changes in the range --- !

  void testFirstClear()
  {
    auto stage = makeStage({{20, 40}});

    // Two fails, then the pass
    auto first = play(stage, 20, 30, false, 3.f, 100);
    CHECK(first.result == AssignmentResult::Counted);
    CHECK(!first.passed);
    CHECK(first.newBest);

    auto second = play(stage, 20, 25, false, 2.f, 200);
    CHECK(second.result == AssignmentResult::Counted);
    // 20->25 is shorter than 20->30
    CHECK(!second.newBest);

    auto const &open = find(stage, "20-40");
    CHECK(open.attempts == 2);
    CHECK(almostEqual(open.timePlayed, 5.f));
    CHECK(almostEqual(open.bestRunFrom, 20.f) && almostEqual(open.bestRunTo, 30.f));
    CHECK(!open.checked);
    CHECK(open.completedAt == 0);
    CHECK(open.completionCounter == 0);

    auto third = play(stage, 15, 45, false, 6.f, 300);
    CHECK(third.result == AssignmentResult::RunPassed);
    CHECK(third.passed);
    CHECK(third.newBest);

    auto const &done = find(stage, "20-40");
    CHECK(done.checked);
    CHECK(done.attempts == 3);
    CHECK(done.attemptsToComplete == 3);
    CHECK(almostEqual(done.timePlayed, 11.f));
    CHECK(almostEqual(done.firstRunFrom, 15.f) && almostEqual(done.firstRunTo, 45.f));
    CHECK(almostEqual(done.bestRunFrom, 15.f) && almostEqual(done.bestRunTo, 45.f));
    CHECK(done.completedAt == 300);
    CHECK(done.completionCounter == 1);
  }

  void testCheckedRange()
  {
    auto stage = makeStage({{20, 40, true}});

    // Another pass of a done range only counts the pass
    auto again = play(stage, 20, 40, false, 4.f, 5000);
    CHECK(again.result == AssignmentResult::CountedChecked);
    CHECK(again.fromChecked);
    CHECK(again.passed);

    auto const &range = find(stage, "20-40");
    CHECK(range.checked);
    CHECK(range.attempts == 6);
    CHECK(range.completionCounter == 2);
    // The first clear stays as it was
    CHECK(range.completedAt == 1000);
    CHECK(range.attemptsToComplete == 5);
    CHECK(almostEqual(range.firstRunFrom, 0.f) && almostEqual(range.firstRunTo, 0.f));

    // A fail on a done range is an attempt, not a pass
    auto fail = play(stage, 25, 35, false, 1.f, 6000);
    CHECK(fail.result == AssignmentResult::CountedChecked);
    CHECK(!fail.passed);
    CHECK(find(stage, "20-40").attempts == 7);
    CHECK(find(stage, "20-40").completionCounter == 2);

    {
      // Every touched range is done, same start: the bigger one
      auto both = makeStage({{10, 20, true}, {10, 30, true}});
      const auto result = play(both, 10, 40);

      CHECK(idOf(result) == "10-30");
      CHECK(result.fromChecked);
      CHECK(result.result == AssignmentResult::CountedChecked);
    }
  }

  // ! --- Closing a stage --- !

  void testStageCompleted()
  {
    auto stage = makeStage({{0, 50, true}, {50, 100}, {25, 75, false, false}});
    CHECK(!isStageCompleted(stage));

    // The last open considered range is passed
    const auto result = play(stage, 50, 100);
    CHECK(result.result == AssignmentResult::RunPassed);
    CHECK(isStageCompleted(stage));

    // A stage of ranges that are all turned off has nothing left to do
    auto off = makeStage({{0, 50, false, false}});
    CHECK(isStageCompleted(off));

    Stage empty;
    CHECK(isStageCompleted(empty));

    auto open = makeStage({{0, 50}, {50, 100}});
    play(open, 0, 50);
    CHECK(!isStageCompleted(open));
  }

  // ! --- The attempt from a start position starts a little below it --- !

  // The screenshots show two decimals: 30.73% is 30.734 and the attempt 30.72% is 30.721,
  // just over eps apart
  void testSpawnOffset()
  {
    {
      // Reported on 2.2091: 30.72-78.66 went to 21.03-63.05 instead of passing 30.73-74.83
      auto stage = makeStage({{11.714f, 50.804f}, {21.034f, 63.054f}, {30.734f, 74.834f}, {40.384f, 87.404f}});
      const auto result = play(stage, 30.721f, 78.66f);

      CHECK(idOf(result) == "30-74");
      CHECK(result.result == AssignmentResult::RunPassed);
      CHECK(find(stage, "30-74").checked);
      CHECK(find(stage, "21-63").attempts == 0);
    }

    {
      // The same with 21.02-86.47: it went to 11.71-50.80
      auto stage = makeStage({{11.714f, 50.804f}, {21.034f, 63.054f}, {30.734f, 74.834f}, {40.384f, 87.404f}});
      const auto result = play(stage, 21.021f, 86.47f);

      CHECK(idOf(result) == "21-63");
      CHECK(result.result == AssignmentResult::RunPassed);
      CHECK(find(stage, "11-50").attempts == 0);
    }

    {
      // A death right after the spawn still counts for the range of that start position
      auto stage = makeStage({{11.714f, 50.804f}, {21.034f, 63.054f}, {30.734f, 74.834f}});
      const auto result = play(stage, 30.721f, 41.18f);

      CHECK(idOf(result) == "30-74");
      CHECK(result.result == AssignmentResult::Counted);
    }

    {
      // The coverage rule passes it too
      auto stage = makeStage({{21.034f, 63.054f}, {30.734f, 74.834f}});
      const auto result = play(stage, 30.721f, 78.66f, true);

      CHECK(idOf(result) == "30-74");
      CHECK(result.result == AssignmentResult::RunPassed);
    }
  }

  // ! --- selectRange alone changes nothing --- !

  void testSelectIsPure()
  {
    auto stage = makeStage({{10, 30}, {20, 30}});
    const RunWindow run{20.f, 40.f};

    const auto assignment = selectRange(stage, run, false);

    CHECK(idOf(assignment) == "20-30");
    CHECK(assignment.result == AssignmentResult::Dropped);
    CHECK(!find(stage, "20-30").checked);
    CHECK(find(stage, "20-30").attempts == 0);

    CHECK(assignment.candidates.size() == 2);
    CHECK(assignment.candidates[0].range->id == "10-30");
    CHECK(almostEqual(assignment.candidates[0].overlap, 10.f));
    CHECK(almostEqual(assignment.candidates[0].coverage, .5f));
    CHECK(!assignment.candidates[0].passable);
    CHECK(assignment.candidates[1].passable);
    CHECK(almostEqual(assignment.candidates[1].coverage, 1.f));
  }
}

int main()
{
  struct Test
  {
    const char *name;
    void (*run)();
  };

  const Test tests[] = {
      {"geometry of an attempt", testGeometry},
      {"nearest start below: README examples", testNearestStartBelow},
      {"nearest start below: details", testNearestStartDetails},
      {"coverage rule", testCoverage},
      {"nothing touched", testDropped},
      {"first clear of a range", testFirstClear},
      {"a range that is already done", testCheckedRange},
      {"stage completion", testStageCompleted},
      {"selectRange changes nothing", testSelectIsPure},
      {"spawn a little below the start position", testSpawnOffset},
  };

  for (auto const &test : tests)
  {
    const int before = failures;
    test.run();
    std::printf("%s %s\n", failures == before ? "ok  " : "FAIL", test.name);
  }

  std::printf("\n%d checks, %d failed\n", checks, failures);
  return failures;
}
