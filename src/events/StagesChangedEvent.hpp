#pragma once
#include <Geode/Geode.hpp>
#include <Geode/loader/Event.hpp>

namespace blitz
{
using namespace geode::prelude;

class StagesChangedEvent : public Event<StagesChangedEvent, bool()>
{
  using Event::Event;
};

} // namespace blitz
