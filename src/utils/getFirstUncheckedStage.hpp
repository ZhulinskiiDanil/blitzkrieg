#include "../serialization/profile/index.hpp"

namespace blitz
{
Stage *getFirstUncheckedStage(Profile &profile);
Stage *getFirstUncheckedStage(std::vector<Stage> &stages);

} // namespace blitz
