#pragma once

#include <Geode/Geode.hpp>

#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <asp/fs/fs.hpp>

#include "SessionAttempt.hpp"

namespace blitz
{
using namespace geode::prelude;

// Log of every attempt since the last reset, saved to session.json.
// It survives restarts of the game, Reset in the Session tab clears it.
class SessionStore
{
public:
  static constexpr std::size_t MAX_ATTEMPTS = 5000;

  static SessionStore *get();

  // Gives the attempt its id, saves in the background and sends SessionChangedEvent
  void add(SessionAttempt attempt);
  void reset();

  // Oldest first
  std::deque<SessionAttempt> const &getAttempts() const { return m_attempts; }
  // When the log was started or last reset
  std::time_t getStartedAt() const { return m_startedAt; }

  // Writes a readable .txt and a .json next to it, returns the .txt path
  geode::Result<asp::fs::Path> exportToFile() const;

private:
  SessionStore();

  asp::fs::Path getPath() const;
  void load();
  void save() const;
  // Many attempts in a row are saved once
  void queueSave();

  // Keeps both lists the same length, drops the oldest past MAX_ATTEMPTS
  void push(SessionAttempt attempt);

  std::deque<SessionAttempt> m_attempts;
  // The JSON of every attempt, made once when it is added. A save only joins them,
  // so it does not turn thousands of attempts into JSON again on every death
  std::deque<std::shared_ptr<const std::string>> m_attemptsJson;
  std::uint64_t m_nextId = 1;
  std::time_t m_startedAt = 0;
  bool m_saveQueued = false;
};

} // namespace blitz
