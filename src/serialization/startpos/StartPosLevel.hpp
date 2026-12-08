#pragma once

#include <string>

namespace blitz
{
struct StartPosLevel
{
    int id;
    int levelId;
    int originalId;
    std::string levelName;
    std::string downloadUrl;
    std::string updatedAt;
    std::string createdAt;
};

} // namespace blitz
