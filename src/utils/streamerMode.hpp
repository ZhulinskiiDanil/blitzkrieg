#pragma once

#include <string>
#include <string_view>

namespace blitz
{
// Streamer mode keeps what is being practiced off the screen:
// names of profiles and levels are shown as their first letter only.
// Every place that puts such a name on the screen goes through here.
namespace streamer
{
  bool isEnabled();

  // The name as it may be shown: masked with streamer mode on, as it is otherwise
  std::string displayName(std::string_view name);
}

} // namespace blitz
