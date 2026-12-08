#include "./mergeProfileStages.hpp"
#include "../serialization/profile/index.hpp"

namespace blitz
{
Profile mergeProfiles(
    const Profile &oldProfile,
    const Profile &newProfile,
    bool automaticallyCloseRuns);

} // namespace blitz
