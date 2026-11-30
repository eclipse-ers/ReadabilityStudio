/********************************************************************************
 * Copyright (c) 2005-2026 Blake Madden
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://www.eclipse.org/legal/epl-2.0.
 *
 * SPDX-License-Identifier: EPL-2.0
 *
 * Contributors:
 *   Blake Madden - initial implementation
 ********************************************************************************/

#ifndef DASHBOARD_DATA_H
#define DASHBOARD_DATA_H

#include "../Wisteria-Dataviz/src/math/safe_math.h"
#include "../Wisteria-Dataviz/src/util/string_util.h"
#include "../readability/readability_test.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

/// @brief A readability test's results, as shown on the dashboard.
struct DashboardTestResult
    {
    /// @brief The test's ID.
    std::wstring m_id;
    /// @brief The test's display name.
    std::wstring m_name;
    /// @brief The type of result the test produces.
    readability::readability_test_type m_testType{
        readability::readability_test_type::grade_level
    };
    /// @brief The grade-level score (NaN if not applicable).
    double m_gradeLevel{ std::numeric_limits<double>::quiet_NaN() };
    /// @brief The index score (NaN if not applicable).
    double m_indexScore{ std::numeric_limits<double>::quiet_NaN() };
    /// @brief The predicted cloze score (NaN if not applicable).
    double m_clozeScore{ std::numeric_limits<double>::quiet_NaN() };
    /// @brief Whether the score met its goal, or empty if the test has no goal.
    std::optional<bool> m_goalPassed;
    };

/// @brief The user's preferred order of what to feature on the dashboard.
struct DashboardRankings
    {
    /// @brief The ranked test IDs to feature as the top score for English projects
    ///     (and languages without their own tests). Empty to use the default order.
    std::vector<std::wstring> m_englishTests;
    /// @brief The ranked test IDs for Spanish projects. Empty to use the default order.
    std::vector<std::wstring> m_spanishTests;
    /// @brief The ranked test IDs for German projects. Empty to use the default order.
    std::vector<std::wstring> m_germanTests;
    /// @brief The ranked readability graph IDs for English projects (and languages without
    ///     their own graphs). Empty to use the default order.
    std::vector<std::wstring> m_englishReadabilityGraphs;
    /// @brief The ranked readability graph IDs for Spanish projects.
    ///     Empty to use the default order.
    std::vector<std::wstring> m_spanishReadabilityGraphs;
    /// @brief The ranked readability graph IDs for German projects.
    ///     Empty to use the default order.
    std::vector<std::wstring> m_germanReadabilityGraphs;
    /// @brief The ranked statistical graph IDs (for all languages).
    ///     Empty to use the default order.
    std::vector<std::wstring> m_statisticalGraphs;

    /// @returns The ranked test IDs for a project's language.
    /// @param language The project's language.
    [[nodiscard]]
    const std::vector<std::wstring>&
    GetTests(const readability::test_language language) const noexcept
        {
        return ForLanguage(language, m_englishTests, m_spanishTests, m_germanTests);
        }

    /// @returns The ranked test IDs for a project's language.
    /// @param language The project's language.
    [[nodiscard]]
    std::vector<std::wstring>& GetTests(const readability::test_language language) noexcept
        {
        return ForLanguage(language, m_englishTests, m_spanishTests, m_germanTests);
        }

    /// @returns The ranked readability graph IDs for a project's language.
    /// @param language The project's language.
    [[nodiscard]]
    const std::vector<std::wstring>&
    GetReadabilityGraphs(const readability::test_language language) const noexcept
        {
        return ForLanguage(language, m_englishReadabilityGraphs, m_spanishReadabilityGraphs,
                           m_germanReadabilityGraphs);
        }

    /// @returns The ranked readability graph IDs for a project's language.
    /// @param language The project's language.
    [[nodiscard]]
    std::vector<std::wstring>&
    GetReadabilityGraphs(const readability::test_language language) noexcept
        {
        return ForLanguage(language, m_englishReadabilityGraphs, m_spanishReadabilityGraphs,
                           m_germanReadabilityGraphs);
        }

    [[nodiscard]]
    bool operator==(const DashboardRankings&) const = default;

  private:
    template<typename ListT>
    [[nodiscard]]
    static ListT& ForLanguage(const readability::test_language language, ListT& english,
                              ListT& spanish, ListT& german) noexcept
        {
        switch (language)
            {
        case readability::test_language::spanish_test:
            return spanish;
        case readability::test_language::german_test:
            return german;
        default:
            return english;
            }
        }
    };

/// @brief Selection and evaluation logic for the dashboard.
class DashboardData
    {
  public:
    /// @brief Grade levels at or above this we will consider to be difficult
    ///     (eighth grade is usually the target for most writers).
    constexpr static double BAD_GRADE_LEVEL{ 9.0 };

    /// @returns @c true if a test's score should be flagged as difficult.
    /// @param result The test result to review.
    /// @details If the test has a goal, then failing the goal is what makes
    ///     a score bad. Otherwise, a grade level (if available) is compared against
    ///     a default threshold. Scores without a grade level are never flagged
    ///     without a goal.
    [[nodiscard]]
    static bool IsScoreBad(const DashboardTestResult& result) noexcept
        {
        if (result.m_goalPassed.has_value())
            {
            return !result.m_goalPassed.value();
            }

        return HasGradeLevel(result.m_testType) && !std::isnan(result.m_gradeLevel) &&
               result.m_gradeLevel >= BAD_GRADE_LEVEL;
        }

    /// @brief The number of tests to feature as the dashboard's top scores.
    constexpr static size_t MAX_FEATURED_TESTS{ 2 };

    /// @brief Selects which tests to feature as the dashboard's top scores.
    /// @param rankedIds The user's ranked list of preferred test IDs.
    /// @param results The project's test results.
    /// @returns The indices into @c results of the first ranked tests found
    ///     (up to @c MAX_FEATURED_TESTS), in ranked order. This will be empty
    ///     if none of the ranked tests are in the results.
    [[nodiscard]]
    static std::vector<size_t> SelectFeaturedTests(const std::vector<std::wstring>& rankedIds,
                                                   const std::vector<DashboardTestResult>& results)
        {
        std::vector<size_t> featured;
        for (const auto& rankedId : rankedIds)
            {
            const auto foundPos = std::ranges::find_if(
                results, [&rankedId](const auto& result)
                { return string_util::stricmp(result.m_id.c_str(), rankedId.c_str()) == 0; });
            if (foundPos == results.cend())
                {
                continue;
                }
            const auto foundIndex = static_cast<size_t>(std::distance(results.cbegin(), foundPos));
            // the ranking may list a test more than once
            if (std::ranges::find(featured, foundIndex) == featured.cend())
                {
                featured.push_back(foundIndex);
                if (featured.size() >= MAX_FEATURED_TESTS)
                    {
                    break;
                    }
                }
            }
        return featured;
        }

    /// @brief Selects which graph (e.g., readability or statistical) to show on the dashboard.
    /// @param rankedGraphIds The user's ranked list of preferred graph IDs.
    /// @param availableGraphIds The graphs available in the project.
    /// @returns The first ranked graph that is available, or empty if none
    ///     of the ranked graphs are available.
    [[nodiscard]]
    static std::optional<std::wstring>
    SelectFavoriteGraph(const std::vector<std::wstring>& rankedGraphIds,
                        const std::vector<std::wstring>& availableGraphIds)
        {
        for (const auto& rankedId : rankedGraphIds)
            {
            const auto foundPos = std::ranges::find_if(
                availableGraphIds, [&rankedId](const auto& graphId)
                { return string_util::stricmp(graphId.c_str(), rankedId.c_str()) == 0; });
            if (foundPos != availableGraphIds.cend())
                {
                return *foundPos;
                }
            }
        return std::nullopt;
        }

    /// @returns @c part as a percentage of @c total, or zero if @c total is zero.
    /// @param part The portion of the total.
    /// @param total The total.
    [[nodiscard]]
    static double Percentage(const double part, const double total)
        {
        return safe_divide(part, total) * 100;
        }

  private:
    [[nodiscard]]
    constexpr static bool HasGradeLevel(const readability::readability_test_type testType) noexcept
        {
        return testType == readability::readability_test_type::grade_level ||
               testType == readability::readability_test_type::index_value_and_grade_level ||
               testType ==
                   readability::readability_test_type::grade_level_and_predicted_cloze_score;
        }
    };

#endif // DASHBOARD_DATA_H
