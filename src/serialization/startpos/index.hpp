#pragma once

#include <Geode/Geode.hpp>

#include "./StartPosLevel.hpp"
#include "./PaginationResponse.hpp"
#include "./GetLevelsResponse.hpp"
#include "../../utils/getOr.hpp"

// matjson looks for Serialize<T> in its own namespace,
// so the specializations stay outside blitz and name its types in full

// ! --- StartPosLevel ---- !
template <>
struct matjson::Serialize<blitz::StartPosLevel>
{
  static geode::Result<blitz::StartPosLevel> fromJson(matjson::Value const &value)
  {
    using namespace blitz;

    return geode::Ok(StartPosLevel{
        .id = getOr<int>(value, "id", -1),
        .levelId = getOr<int>(value, "level_id", -1),
        .originalId = getOr<int>(value, "original_id", -1),
        .levelName = getOr<std::string>(value, "levelname", ""),
        .downloadUrl = getOr<std::string>(value, "download_url", ""),
        .updatedAt = getOr<std::string>(value, "updated_at", ""),
        .createdAt = getOr<std::string>(value, "created_at", "")});
  }

  static matjson::Value toJson(blitz::StartPosLevel const &glr)
  {
    auto obj = matjson::Value::object();
    obj["id"] = glr.id;
    obj["level_id"] = glr.levelId;
    obj["original_id"] = glr.originalId;
    obj["levelname"] = glr.levelName;
    obj["download_url"] = glr.downloadUrl;
    obj["created_id"] = glr.createdAt;
    obj["updated_id"] = glr.updatedAt;
    return obj;
  }
};

template <>
struct matjson::Serialize<std::vector<blitz::StartPosLevel>>
{
  static geode::Result<std::vector<blitz::StartPosLevel>> fromJson(matjson::Value const &value)
  {
    using namespace blitz;

    std::vector<StartPosLevel> result;
    if (value.isArray())
    {
      for (auto const &item : value)
      {
        result.push_back(item.as<StartPosLevel>().unwrapOr(StartPosLevel{}));
      }
    }
    return geode::Ok(result);
  }

  static matjson::Value toJson(std::vector<blitz::StartPosLevel> const &levels)
  {
    auto arr = matjson::Value::array();
    for (auto const &l : levels)
      arr.push(l);
    return arr;
  }
};

// ! --- PaginationResponse --- !
template <typename T>
struct matjson::Serialize<blitz::PaginationResponse<T>>
{
  static geode::Result<blitz::PaginationResponse<T>> fromJson(matjson::Value const &value)
  {
    using namespace blitz;

    return geode::Ok(PaginationResponse{
        .data = getOr<T>(value, "data", {}),
        .page = getOr<int>(value, "page", 0),
        .totalPages = getOr<int>(value, "totalPages", 0),
        .total = getOr<int>(value, "total", 0)});
  }

  static matjson::Value toJson(blitz::PaginationResponse<T> const &glr)
  {
    auto obj = matjson::Value::object();
    obj["data"] = glr.data;
    obj["page"] = glr.page;
    obj["totalPages"] = glr.totalPages;
    obj["total"] = glr.total;
    return obj;
  }
};
