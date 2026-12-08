#pragma once
#include <string>

namespace blitz
{
struct TimeParts
{
  int days;
  int hours;
  int minutes;
  int seconds;
};

TimeParts splitTime(double seconds);

} // namespace blitz
