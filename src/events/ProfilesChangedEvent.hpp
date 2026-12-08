#pragma once
#include <Geode/Geode.hpp>
#include <Geode/loader/Event.hpp>

namespace blitz
{
using namespace geode::prelude;

class ProfilesChangedEvent : public Event<ProfilesChangedEvent, bool()>
{
    using Event::Event;
};

} // namespace blitz
