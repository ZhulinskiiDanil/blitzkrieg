// Tests of the streamer mode name mask.
// No framework: every CHECK that fails prints its line, the exit code is the number of failures.

#include <cstdio>
#include <string>

#include "utils/maskName.hpp"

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
}

int main()
{
  // The first letter stays, the rest is gone
  CHECK(maskName("Bloodbath") == "B...");
  CHECK(maskName("b") == "b...");
  CHECK(maskName("42 startpos copy") == "4...");

  // Names that differ only after the first letter look the same
  CHECK(maskName("Tidal Wave") == maskName("Tartarus"));

  // Spaces in front are not a letter
  CHECK(maskName("   Slaughterhouse") == "S...");
  CHECK(maskName("\t\nAcheron") == "A...");

  // Nothing to show
  CHECK(maskName("") == "...");
  CHECK(maskName("    ") == "...");

  // A letter of two, three and four bytes is kept whole
  CHECK(maskName("\xD0\x91\xD0\xBB\xD0\xB8\xD1\x86") == "\xD0\x91...");
  CHECK(maskName("\xE5\x9C\xB0\xE7\x8D\x84") == "\xE5\x9C\xB0...");
  CHECK(maskName("\xF0\x9F\x94\xA5 fire") == "\xF0\x9F\x94\xA5...");

  // Broken text gives no half of a character away
  CHECK(maskName("\xD0") == "...");
  CHECK(maskName("\xE5\x9C") == "...");
  CHECK(maskName("\xD0zz") == "...");
  CHECK(maskName("\x91\xD0\xBB") == "...");
  CHECK(maskName("\xFF name") == "...");

  std::printf("%s streamer mode name mask\n", failures == 0 ? "ok  " : "FAIL");
  std::printf("\n%d checks, %d failed\n", checks, failures);
  return failures;
}
