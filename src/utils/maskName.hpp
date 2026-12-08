#pragma once

#include <string>
#include <string_view>

namespace blitz
{
// A name reduced to its first letter: "Bloodbath" -> "B...".
// The letter is taken whole, also when it is not a Latin one.
// Plain text work, no game and no settings, so it can be tested on its own.
std::string maskName(std::string_view name);

} // namespace blitz
