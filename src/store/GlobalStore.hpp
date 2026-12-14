#pragma once

#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <cvolton.level-id-api/include/EditorIDs.hpp>

#include <asp/fs/fs.hpp>
#include <string>
#include <unordered_map>
#include <vector>

#include "../utils/getSavedProfiles.hpp"
#include "../utils/linkProfileWithLevel.hpp"
#include "../utils/isStageDeepChecked.hpp"
#include "../events/RunClosedEvent.hpp"

#include "../serialization/profile/index.hpp"
#include "./SessionStore/SessionAttempt.hpp"

namespace blitz
{
using namespace geode::prelude;

class GlobalStore
{
public:
    static GlobalStore *get();

    // ! --- Profiles API --- !
    std::vector<Profile> const &getProfiles() const;

    void addProfile(Profile const &profile);

    // Returns the number of added profiles.
    // Profiles with an existing ID are skipped unless overwrite is true,
    // overwritten ones are not counted as added.
    std::size_t addProfiles(
        std::vector<Profile> const &newProfiles,
        bool overwrite = false);

    void updateProfile(Profile const &profile);
    void upProfileById(std::string const &profileId);
    void removeProfileById(std::string const &id);

    // Reads every profile from disk again, after a backup was restored.
    // Profile pointers taken before are no longer valid.
    void reloadProfiles();

    void pinProfileById(
        std::string const &profileId,
        bool isPinned);

    bool isProfilePinned(std::string const &profileId);

    // ! --- Current Run API --- !
    void setRunStart(float start);
    void setRunEnd(float end);
    void resetRun();

    // report receives where the attempt went and why, for the session log
    int checkRun(
        std::string const &profileId,
        float timePlayed = 0.f,
        SessionAttempt *report = nullptr);

    // ! --- Search API --- !
    Profile *getProfileById(std::string const &profileId);
    Profile *getProfileByLevel(GJGameLevel *level);
    Profile *getProfileByLevel(std::string const &levelId);

    // Forgets which profile each level is linked to.
    // Called after a link was written or the profile list changed.
    void invalidateLevelLinks() const;

    Range getCurrentRange(std::string const &profileId);

private:
    GlobalStore();

    std::vector<Profile> loadProfiles() const;

    void saveProfile(Profile const &profile) const;
    void saveProfileIndex() const;

    asp::fs::Path getProfilesDir() const;

    asp::fs::Path getProfilePath(
        std::string const &profileId) const;

    std::vector<Profile> m_profiles;

    // Level id -> linked profile id, empty when the level has none.
    // Filled on the first lookup of a level, the links themselves are saved values.
    mutable std::unordered_map<std::string, std::string> m_levelLinks;

    float runStart = 0.f;
    float runEnd = 0.f;
};

} // namespace blitz
