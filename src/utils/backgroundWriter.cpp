#include "backgroundWriter.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace blitz
{
using namespace geode::prelude;

namespace
{
  struct Job
  {
    asp::fs::Path path;
    std::function<std::string()> produce;
  };

  struct State
  {
    std::mutex mutex;
    std::condition_variable hasWork;
    std::condition_variable idle;

    std::deque<Job> pending;
    bool writing = false;
    bool started = false;
  };

  // Never destroyed: the thread waits on it until the process ends,
  // destroying it with the static objects would pull it from under the thread
  State &state()
  {
    static auto *instance = new State();
    return *instance;
  }

  void run()
  {
    auto &s = state();
    std::unique_lock lock(s.mutex);

    while (true)
    {
      s.hasWork.wait(lock, [&]
                     { return !s.pending.empty(); });

      auto job = std::move(s.pending.front());
      s.pending.pop_front();
      s.writing = true;

      lock.unlock();

      const auto content = job.produce();
      auto result = file::writeStringSafe(job.path, content);

      if (result.isErr())
        log::error("Failed to save {}: {}", job.path, result.unwrapErr());

      lock.lock();
      s.writing = false;

      if (s.pending.empty())
        s.idle.notify_all();
    }
  }
} // namespace

void backgroundWriter::write(asp::fs::Path path, std::string content)
{
  write(
      std::move(path),
      [content = std::move(content)]() mutable
      {
        return std::move(content);
      });
}

void backgroundWriter::write(asp::fs::Path path, std::function<std::string()> produce)
{
  auto &s = state();

  {
    std::lock_guard lock(s.mutex);

    auto queued = std::find_if(
        s.pending.begin(),
        s.pending.end(),
        [&](Job const &job)
        {
          return job.path == path;
        });

    if (queued != s.pending.end())
      queued->produce = std::move(produce);
    else
      s.pending.push_back({std::move(path), std::move(produce)});

    if (!s.started)
    {
      s.started = true;
      std::thread(run).detach();
    }
  }

  s.hasWork.notify_one();
}

void backgroundWriter::flush()
{
  auto &s = state();
  std::unique_lock lock(s.mutex);

  s.idle.wait(lock, [&]
              { return s.pending.empty() && !s.writing; });
}

} // namespace blitz

// The last attempts are on disk before the game closes
$on_game(Exiting)
{
  blitz::backgroundWriter::flush();
}
