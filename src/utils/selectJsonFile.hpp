#pragma once

#include <functional>
#include <string>

namespace blitz
{
void selectJsonFile(std::function<void(std::string)> callback);

} // namespace blitz
