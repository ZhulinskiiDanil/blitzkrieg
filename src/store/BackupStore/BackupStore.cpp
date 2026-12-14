#include "BackupStore.hpp"

#include <algorithm>
#include <fmt/chrono.h>
#include <asp/fs/fs.hpp>

#include "../GlobalStore.hpp"
#include "../../events/ProfilesChangedEvent.hpp"
#include "../../utils/getOr.hpp"
#include "../../utils/backgroundWriter.hpp"

namespace blitz
{
using namespace geode::prelude;

namespace
{
  const char *META_FILE = "meta.json";
  const char *PROFILES_FOLDER = "profiles";

  asp::fs::Path getProfilesDir()
  {
    return Mod::get()->getSaveDir() / "profiles";
  }

  std::string toString(asp::fs::PathView path)
  {
    return path.string();
  }

  // Geode 5: the folders are read with std::filesystem, asp has no directory iterators here.
  // Every call takes an error_code, nothing throws

  // The files of a folder, not its subfolders
  std::vector<std::filesystem::path> listFiles(asp::fs::Path const &dir)
  {
    std::vector<std::filesystem::path> files;
    std::error_code ec;

    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
    {
      std::error_code typeError;

      if (it->is_regular_file(typeError))
        files.push_back(it->path());
    }

    return files;
  }

  // Copies the files of a folder, not its subfolders
  geode::Result<> copyFiles(asp::fs::Path const &from, asp::fs::Path const &to)
  {
    if (auto result = asp::fs::createDirAll(to); result.isErr())
      return geode::Err(fmt::format("Failed to create {}: {}", toString(to), result.unwrapErr().message()));

    std::error_code ec;

    if (!std::filesystem::is_directory(from, ec))
      return geode::Err(fmt::format("Failed to read {}", toString(from)));

    for (auto const &path : listFiles(from))
    {
      // asp::fs::copy replaces an existing file
      if (auto result = asp::fs::copy(path, to / path.filename()); result.isErr())
        return geode::Err(fmt::format("Failed to copy {}: {}", toString(path.filename()), result.unwrapErr().message()));
    }

    return geode::Ok();
  }

  std::uintmax_t getFolderSize(asp::fs::Path const &path)
  {
    std::uintmax_t size = 0;
    std::error_code ec;

    for (std::filesystem::recursive_directory_iterator it(path, ec), end; !ec && it != end; it.increment(ec))
    {
      std::error_code fileError;

      if (!it->is_regular_file(fileError))
        continue;

      const auto fileSize = it->file_size(fileError);

      if (!fileError)
        size += fileSize;
    }

    return size;
  }

  bool isEmptyDir(asp::fs::Path const &path)
  {
    std::error_code ec;
    std::filesystem::directory_iterator it(path, ec);

    return ec || it == std::filesystem::directory_iterator();
  }

  // Backup ids are folder names made by create(), nothing else is touched
  bool isValidId(std::string const &id)
  {
    return !id.empty() &&
           id.find("..") == std::string::npos &&
           id.find('/') == std::string::npos &&
           id.find('\\') == std::string::npos;
  }
}

const char *getBackupReasonName(BackupReason reason)
{
  switch (reason)
  {
  case BackupReason::Manual:
    return "Manual";
  case BackupReason::BeforeDelete:
    return "Before delete";
  case BackupReason::BeforeImport:
    return "Before import";
  case BackupReason::BeforeStartposChange:
    return "Before start pos change";
  case BackupReason::BeforeRestore:
    return "Before restore";
  default:
    return "Automatic";
  }
}

BackupStore *BackupStore::get()
{
  static BackupStore instance;
  return &instance;
}

asp::fs::Path BackupStore::getDir() const
{
  return Mod::get()->getSaveDir() / "backups";
}

// ! --- Create --- !

geode::Result<BackupInfo> BackupStore::create(BackupReason reason, std::string const &note)
{
  const auto profilesDir = getProfilesDir();

  // The backup copies the files as they were last saved
  backgroundWriter::flush();

  if (!asp::fs::exists(profilesDir) || isEmptyDir(profilesDir))
    return geode::Err("There are no profiles to back up");

  // ! --- A free folder name, two backups can land in one second --- !
  const auto now = std::time(nullptr);
  const auto baseId = fmt::format("{:%Y%m%d-%H%M%S}", geode::localtime(now));

  std::string id = baseId;

  for (int i = 2; asp::fs::exists(getDir() / id); ++i)
    id = fmt::format("{}-{}", baseId, i);

  const auto path = getDir() / id;

  if (auto result = copyFiles(profilesDir, path / PROFILES_FOLDER); result.isErr())
  {
    (void)asp::fs::removeDirAll(path);
    return geode::Err(result.unwrapErr());
  }

  // ! --- Meta --- !
  BackupInfo info;
  info.id = id;
  info.path = path;
  info.createdAt = now;
  info.reason = reason;
  info.note = note;

  for (auto const &profile : GlobalStore::get()->getProfiles())
    info.profileNames.push_back(profile.profileName);

  auto names = matjson::Value::array();

  for (auto const &name : info.profileNames)
    names.push(name);

  auto meta = matjson::Value::object();
  meta["createdAt"] = info.createdAt;
  meta["reason"] = static_cast<int>(reason);
  meta["reasonName"] = getBackupReasonName(reason);
  meta["note"] = note;
  meta["profileNames"] = names;

  if (auto result = file::writeStringSafe(path / META_FILE, meta.dump()); result.isErr())
    log::warn("Failed to write backup meta {}: {}", id, result.unwrapErr());

  info.size = getFolderSize(path);

  log::info("Profiles backed up to {} ({})", id, getBackupReasonName(reason));

  rotate();

  return geode::Ok(info);
}

void BackupStore::createAutomaticIfDue()
{
  if (!Mod::get()->getSettingValue<bool>("auto-backups"))
    return;

  const auto intervalHours = Mod::get()->getSettingValue<int64_t>("backups-interval");
  std::time_t lastAutomatic = 0;

  for (auto const &backup : list())
  {
    if (backup.reason == BackupReason::Automatic)
    {
      lastAutomatic = backup.createdAt;
      break;
    }
  }

  if (lastAutomatic > 0 && std::time(nullptr) - lastAutomatic < intervalHours * 60 * 60)
    return;

  if (auto result = create(BackupReason::Automatic); result.isErr())
    log::info("Automatic backup skipped: {}", result.unwrapErr());
}

// ! --- List --- !

std::vector<BackupInfo> BackupStore::list() const
{
  std::vector<BackupInfo> backups;

  std::error_code ec;

  for (std::filesystem::directory_iterator it(getDir(), ec), end; !ec && it != end; it.increment(ec))
  {
    std::error_code typeError;

    if (!it->is_directory(typeError))
      continue;

    BackupInfo info;
    info.path = it->path();
    info.id = toString(it->path().filename());

    if (auto meta = file::readJson(info.path / META_FILE); meta.isOk())
    {
      auto json = meta.unwrap();

      info.createdAt = getOr<std::time_t>(json, "createdAt", 0);
      info.reason = static_cast<BackupReason>(getOr<int>(json, "reason", 0));
      info.note = getOr<std::string>(json, "note", "");
      info.profileNames = getOr<std::vector<std::string>>(json, "profileNames", {});
    }

    // A folder without meta still shows up, dated by the folder itself
    if (info.createdAt <= 0)
    {
      std::error_code timeError;
      const auto modified = std::filesystem::last_write_time(info.path, timeError);

      if (!timeError)
        info.createdAt = std::chrono::system_clock::to_time_t(
            std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                modified - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now()));
    }

    info.size = getFolderSize(info.path);
    backups.push_back(std::move(info));
  }

  std::sort(backups.begin(), backups.end(), [](BackupInfo const &a, BackupInfo const &b)
            { return a.createdAt != b.createdAt ? a.createdAt > b.createdAt : a.id > b.id; });

  return backups;
}

// ! --- Restore and remove --- !

geode::Result<> BackupStore::restore(std::string const &id)
{
  if (!isValidId(id))
    return geode::Err("Invalid backup");

  const auto source = getDir() / id / PROFILES_FOLDER;

  if (!asp::fs::exists(source))
    return geode::Err("The backup has no profiles folder");

  // ! The current state can be brought back too
  if (auto result = create(BackupReason::BeforeRestore, id); result.isErr())
    log::info("No backup before restore: {}", result.unwrapErr());

  // ! Replace the files, the folder itself stays
  const auto profilesDir = getProfilesDir();

  for (auto const &path : listFiles(profilesDir))
    (void)asp::fs::removeFile(path);

  if (auto result = copyFiles(source, profilesDir); result.isErr())
    return result;

  GlobalStore::get()->reloadProfiles();
  ProfilesChangedEvent().send();

  return geode::Ok();
}

geode::Result<> BackupStore::remove(std::string const &id)
{
  if (!isValidId(id))
    return geode::Err("Invalid backup");

  if (auto result = asp::fs::removeDirAll(getDir() / id); result.isErr())
    return geode::Err(fmt::format("Failed to delete the backup: {}", result.unwrapErr().message()));

  return geode::Ok();
}

void BackupStore::rotate()
{
  const auto keep = std::max<int64_t>(1, Mod::get()->getSettingValue<int64_t>("backups-keep"));
  int64_t automatic = 0;

  for (auto const &backup : list())
  {
    if (backup.reason != BackupReason::Automatic)
      continue;

    if (++automatic > keep)
      (void)remove(backup.id);
  }
}

} // namespace blitz
