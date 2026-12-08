#pragma once

#include <string>
#include <vector>
#include "Range.hpp"

namespace blitz
{
struct Stage
{
  std::string id;

  int stage = 0;
  bool checked = false;

  std::string note;

  int completionCounter = 0;

  std::vector<Range> ranges;
};

} // namespace blitz
