#include "StageRangeMeta.hpp"

#include <algorithm>
#include <cmath>

#include <fmt/core.h>

#include "../../../../utils/formatCompletedAt.hpp"
#include "../../../../utils/formatTimePlayed.hpp"

namespace blitz
{
namespace
{
    std::string formatCount(
        int count,
        std::string_view singular,
        std::string_view plural)
    {
        return fmt::format(
            "{} <small>{}</small>",
            count,
            count == 1 ? singular : plural);
    }

    std::string formatPercentage(float value)
    {
        const int hundredths =
            static_cast<int>(std::round(value * 100.f));

        const int whole = hundredths / 100;
        const int decimal = std::abs(hundredths % 100);

        return fmt::format(
            "{}<small>.{:02d}%</small>",
            whole,
            decimal);
    }

    std::string formatRun(float from, float to)
    {
        return fmt::format(
            "{} - {}",
            formatPercentage(from),
            formatPercentage(to));
    }

    float runLength(float from, float to)
    {
        return std::abs(to - from);
    }

    std::string compactNote(std::string note)
    {
        std::replace(note.begin(), note.end(), '\n', ' ');
        std::replace(note.begin(), note.end(), '\r', ' ');

        // In characters, not bytes
        constexpr std::size_t maxLength = 42;
        std::size_t length = 0;

        for (std::size_t i = 0; i < note.size(); ++i)
        {
            // Continuation bytes of a UTF-8 character are not counted
            if ((static_cast<unsigned char>(note[i]) & 0xC0) == 0x80)
                continue;

            if (length == maxLength)
            {
                // Cut on a character boundary, bitmap fonts have no ellipsis glyph
                note.erase(i);

                while (!note.empty() && note.back() == ' ')
                    note.pop_back();

                return note + "...";
            }

            ++length;
        }

        return note;
    }
}

std::vector<MetaData> buildRangeMetaData(Range const &range)
{
    const bool isCompleted =
        range.checked;

    const bool isAutoClosed =
        isCompleted &&
        range.automaticallyClosed;

    const bool isManualClosed =
        isCompleted &&
        !isAutoClosed &&
        range.attemptsToComplete <= 0;

    const bool hasFirstClear =
        range.firstRunFrom >= 0.f &&
        range.firstRunTo > 0.f;

    const bool hasBestRun =
        range.bestRunFrom >= 0.f &&
        range.bestRunTo > 0.f;

    const std::string activity =
        fmt::format(
            "{} / {}",
            formatCount(
                range.attempts,
                "attempt",
                "attempts"),
            formatTimePlayed(
                range.timePlayed));

    const std::string firstClear =
        hasFirstClear
            ? formatRun(
                  range.firstRunFrom,
                  range.firstRunTo)
            : "<small>None</small>";

    std::string bestRun =
        hasBestRun
            ? formatRun(
                  range.bestRunFrom,
                  range.bestRunTo)
            : "<small>None</small>";

    if (hasBestRun)
    {
        bestRun += fmt::format(
            " <small>+{:.2f}%</small>",
            runLength(
                range.bestRunFrom,
                range.bestRunTo));
    }

    std::vector<MetaData> data;

    data.push_back({
        "Activity:",
        activity,
    });

    data.push_back({
        "First Clear:",
        firstClear,
    });

    data.push_back({
        "Best Run:",
        bestRun,
    });

    if (isManualClosed)
    {
        data.push_back({
            "Status:",
            "<small>Manually closed</small>",
        });
    }
    else if (isAutoClosed)
    {
        data.push_back({
            "Status:",
            "<small>Automatically closed</small>",
        });
    }
    else if (!isCompleted)
    {
        data.push_back({
            "Status:",
            "<small>Not completed</small>",
        });
    }
    else
    {
        data.push_back({
            "Clear Attempts:",
            fmt::format(
                "<small>in</small> {}",
                formatCount(
                    range.attemptsToComplete,
                    "attempt",
                    "attempts")),
        });

        data.push_back({
            "Passes:",
            formatCount(
                range.completionCounter,
                "pass",
                "passes"),
        });

        if (range.attempts > 0)
        {
            const float passRate =
                100.f *
                static_cast<float>(
                    range.completionCounter) /
                static_cast<float>(
                    range.attempts);

            data.push_back({
                "Pass Rate:",
                fmt::format(
                    "{:.1f}<small>%</small> "
                    "<small>({}/{})</small>",
                    passRate,
                    range.completionCounter,
                    range.attempts),
            });
        }
    }

    if (const auto completedAt =
            formatCompletedAt(
                range.completedAt);
        !completedAt.empty())
    {
        data.push_back({
            "Completed:",
            fmt::format(
                "<small>{}</small>",
                completedAt),
        });
    }

    if (!range.note.empty())
    {
        data.push_back({
            "Note:",
            fmt::format(
                "<small>{}</small>",
                compactNote(
                    range.note)),
        });
    }

    std::reverse(
        data.begin(),
        data.end());

    return data;
}

} // namespace blitz
