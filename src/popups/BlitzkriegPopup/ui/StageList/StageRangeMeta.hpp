#pragma once

#include <vector>

#include "MetaTable.hpp"
#include "../../../../serialization/profile/Range.hpp"

namespace blitz
{
// The rows of the statistics table of a run: activity, first clear, best run,
// status or pass numbers, completion date and note. Bottom row first,
// the way MetaTable lays them out.
std::vector<MetaData> buildRangeMetaData(Range const &range);

} // namespace blitz
