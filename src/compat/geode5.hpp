#pragma once

// Geode 5 (GD 2.2081) build only. The code of this branch is written against the
// Geode 6 API of the main branch; this header fills the gaps so most changes can be
// cherry-picked between the branches as they are.

#include <filesystem>

#include <asp/fs/fs.hpp>

namespace asp::fs
{
// Geode 6 has its own path type, Geode 5 uses std::filesystem::path everywhere
using Path = std::filesystem::path;
using PathView = std::filesystem::path const &;
} // namespace asp::fs
