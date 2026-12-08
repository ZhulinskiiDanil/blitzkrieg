#pragma once

#include "./PaginationResponse.hpp"
#include "./StartPosLevel.hpp"

namespace blitz
{
using GetLevelsResponse = PaginationResponse<std::vector<StartPosLevel>>;

} // namespace blitz
