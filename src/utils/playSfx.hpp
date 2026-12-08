#pragma once

namespace blitz
{
enum class SfxKind
{
  // A run was passed
  Progress,
  // A stage was closed
  Stage
};

// Creates the channel group of the mod and applies the volume settings
void prepareSfx();

// Plays the sound of the kind, custom files when they are set.
// Respects "disable-run-notification-sound".
void playSfx(SfxKind kind);

} // namespace blitz
