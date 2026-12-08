#include "maskName.hpp"

#include <cstddef>

namespace blitz
{
namespace
{
  bool isSpace(unsigned char c)
  {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
  }

  bool isContinuation(unsigned char c)
  {
    return (c & 0xC0) == 0x80;
  }

  // How many bytes the UTF-8 character that starts with `lead` takes
  std::size_t characterLength(unsigned char lead)
  {
    if (lead < 0x80)
      return 1;
    if ((lead & 0xE0) == 0xC0)
      return 2;
    if ((lead & 0xF0) == 0xE0)
      return 3;
    if ((lead & 0xF8) == 0xF0)
      return 4;

    // Not a valid first byte
    return 0;
  }
}

std::string maskName(std::string_view name)
{
  static const std::string HIDDEN = "...";

  std::size_t start = 0;

  while (start < name.size() && isSpace(static_cast<unsigned char>(name[start])))
    ++start;

  if (start == name.size())
    return HIDDEN;

  const std::size_t length = characterLength(static_cast<unsigned char>(name[start]));

  // A broken name gives no letter away rather than half of a character
  if (length == 0 || start + length > name.size())
    return HIDDEN;

  for (std::size_t i = 1; i < length; ++i)
  {
    if (!isContinuation(static_cast<unsigned char>(name[start + i])))
      return HIDDEN;
  }

  return std::string(name.substr(start, length)) + HIDDEN;
}

} // namespace blitz
