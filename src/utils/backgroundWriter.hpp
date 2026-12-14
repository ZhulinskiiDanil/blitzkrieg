#pragma once

#include <functional>
#include <string>

#include <asp/fs/fs.hpp>

namespace blitz
{
// Writes save files on a background thread, so a death in a level never waits for the disk.
// Writes are done one at a time, in the order they were queued.
namespace backgroundWriter
{
  // Queues a file. A queued write of the same path that has not started yet is replaced,
  // only the latest content of a file is written.
  void write(asp::fs::Path path, std::string content);

  // Same, the content is built on the background thread. `produce` must not touch
  // anything of the game or the stores: give it its own copy of the data.
  void write(asp::fs::Path path, std::function<std::string()> produce);

  // Blocks until every queued write is on disk. Call it before reading, copying
  // or deleting a file that can be queued, and when the game exits.
  void flush();
} // namespace backgroundWriter

} // namespace blitz
