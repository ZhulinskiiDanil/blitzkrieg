#pragma once
#include <Geode/Geode.hpp>
#include <Geode/loader/Event.hpp>

namespace blitz
{
using namespace geode::prelude;

class ProfileChangedEvent : public Event<ProfileChangedEvent, bool()>
{
  using Event::Event;
};

} // namespace blitz
