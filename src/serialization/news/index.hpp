#pragma once

#include <Geode/Geode.hpp>

#include <vector>

#include "NewsAction.hpp"
#include "NewsItem.hpp"
#include "GetNewsResponse.hpp"

#include "../../utils/getOr.hpp"

// matjson looks for Serialize<T> in its own namespace,
// so the specializations stay outside blitz and name its types in full

// ! --- NewsAction --- !

template <>
struct matjson::Serialize<blitz::NewsAction>
{
  static geode::Result<blitz::NewsAction> fromJson(
      matjson::Value const &value)
  {
    using namespace blitz;

    NewsAction action;

    action.label =
        getOr<std::string>(
            value,
            "label",
            "");

    action.type = newsActionTypeFromString(
        getOr<std::string>(
            value,
            "type",
            "unknown"));

    action.value =
        getOr<std::string>(
            value,
            "value",
            "");

    return geode::Ok(action);
  }

  static matjson::Value toJson(
      blitz::NewsAction const &action)
  {
    using namespace blitz;

    auto object =
        matjson::Value::object();

    object["label"] =
        action.label;

    object["type"] =
        newsActionTypeToString(
            action.type);

    object["value"] =
        action.value;

    return object;
  }
};

// ! --- BlitzNewsItem --- !

template <>
struct matjson::Serialize<blitz::BlitzNewsItem>
{
  static geode::Result<blitz::BlitzNewsItem> fromJson(
      matjson::Value const &value)
  {
    using namespace blitz;

    BlitzNewsItem news;

    news.id =
        getOr<std::string>(
            value,
            "id",
            "");

    news.type = newsTypeFromString(
        getOr<std::string>(
            value,
            "type",
            "unknown"));

    news.title =
        getOr<std::string>(
            value,
            "title",
            "");

    news.description =
        getOr<std::string>(
            value,
            "description",
            "");

    news.publishedAt =
        getOr<std::time_t>(
            value,
            "publishedAt",
            0);

    news.pinned =
        getOr<bool>(
            value,
            "pinned",
            false);

    auto actionsValue =
        value.get("actions");

    if (actionsValue.isOk())
    {
      auto actionsResult =
          actionsValue
              .unwrap()
              .as<std::vector<NewsAction>>();

      if (actionsResult.isErr())
      {
        return geode::Err(
            fmt::format(
                "Failed to parse news actions: {}",
                actionsResult.unwrapErr()));
      }

      news.actions =
          actionsResult.unwrap();
    }

    return geode::Ok(news);
  }

  static matjson::Value toJson(
      blitz::BlitzNewsItem const &news)
  {
    using namespace blitz;

    auto object =
        matjson::Value::object();

    object["id"] =
        news.id;

    object["type"] =
        newsTypeToString(
            news.type);

    object["title"] =
        news.title;

    object["description"] =
        news.description;

    object["publishedAt"] =
        news.publishedAt;

    object["pinned"] =
        news.pinned;

    auto actions =
        matjson::Value::array();

    for (auto const &action :
         news.actions)
    {
      actions.push(action);
    }

    object["actions"] =
        actions;

    return object;
  }
};

// ! --- GetNewsResponse --- !

template <>
struct matjson::Serialize<blitz::GetNewsResponse>
{
  static geode::Result<blitz::GetNewsResponse> fromJson(
      matjson::Value const &value)
  {
    using namespace blitz;

    GetNewsResponse response;

    auto dataValue =
        value.get("data");

    if (dataValue.isErr())
      return geode::Err(
          "Missing news data");

    if (!dataValue.unwrap().isArray())
      return geode::Err(
          "News data must be an array");

    for (auto const &item :
         dataValue.unwrap())
    {
      auto newsResult =
          item.as<BlitzNewsItem>();

      if (newsResult.isErr())
      {
        return geode::Err(
            fmt::format(
                "Failed to parse news item: {}",
                newsResult.unwrapErr()));
      }

      response.data.push_back(
          newsResult.unwrap());
    }

    response.page =
        getOr<int>(
            value,
            "page",
            1);

    response.limit =
        getOr<int>(
            value,
            "limit",
            20);

    response.totalPages =
        getOr<int>(
            value,
            "totalPages",
            0);

    response.total =
        getOr<int>(
            value,
            "total",
            0);

    return geode::Ok(response);
  }
};
