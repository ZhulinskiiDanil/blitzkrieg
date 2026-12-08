#pragma once

#include <vector>
#include <string>
#include <Geode/Geode.hpp>
#include "../serialization/profile/index.hpp"
#include "generateStages.hpp"

namespace blitz
{
matjson::Value generateProfile(const std::string &profileName, const std::vector<float> &sps);

} // namespace blitz
