#pragma once

namespace blitz
{
// Settings read on hot paths (every frame or every attempt).
// The values are cached and follow the settings popup through listeners,
// so reading them costs nothing.
namespace settings
{
  bool isSpeedhackDetectionEnabled();
  bool isPracticeModeIgnored();
  bool isCoverageRunAssignmentEnabled();
  bool areRunNotificationsDisabled();
  bool isRunNotificationSoundDisabled();
}

} // namespace blitz
