#pragma once

#include <string>
#include <vector>

namespace blitz
{
template <typename T>
struct PaginationResponse
{
    T data;
    int page;
    int totalPages;
    int total;
};

} // namespace blitz
