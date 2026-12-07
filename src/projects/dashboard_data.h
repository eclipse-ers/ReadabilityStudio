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

#include "../Wisteria-Dataviz/src/math/mathematics.h"
#include "../Wisteria-Dataviz/src/math/safe_math.h"
#include "../Wisteria-Dataviz/src/math/statistics.h"
#include "../Wisteria-Dataviz/src/util/string_util.h"
#include "../readability/readability.h"
#include "../readability/readability_test.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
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

/// @brief A summary of a test's scores across a batch's documents.
struct DashboardScoreSummary
    {
    /// @brief The number of valid scores.
    size_t m_count{ 0 };
    /// @brief The mean score (NaN if no valid scores).
    double m_mean{ std::numeric_limits<double>::quiet_NaN() };
    /// @brief The median score (NaN if no valid scores).
    double m_median{ std::numeric_limits<double>::quiet_NaN() };
    /// @brief The lowest score (NaN if no valid scores).
    double m_min{ std::numeric_limits<double>::quiet_NaN() };
    /// @brief The highest score (NaN if no valid scores).
    double m_max{ std::numeric_limits<double>::quiet_NaN() };
    };

/// @brief A key word and how often it appears, as shown on the dashboard.
struct DashboardKeyWord
    {
    /// @brief The word.
    std::wstring m_word;
    /// @brief The number of times the word (and its variations) appears.
    size_t m_frequency{ 0 };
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
    /// @brief Whether to show the featured readability graph.
    bool m_showReadabilityGraph{ true };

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
    /// @brief Predicted cloze scores below this we will consider to be difficult
    ///     (refer to Bormuth 1969).
    constexpr static double BAD_CLOZE_SCORE{ 35.0 };

    /// @brief Reviews a test's score against its goal or a default threshold.
    /// @param result The test result to review.
    /// @returns @c true if the score is difficult, @c false if it is not,
    ///     or empty if there is no goal or default threshold to review it against.
    /// @details If the test has a goal, then failing the goal is what makes
    ///     a score bad. Otherwise, the test's main score (see GetScore()) is compared
    ///     against a default threshold:
    ///     - A grade level,
    ///     - or a predicted cloze score,
    ///     - or an index score from Flesch Reading Ease (or one of its variations
    ///       with the same scale), where "fairly difficult" or harder is bad.\n
    ///     Other index scores are not reviewed without a goal, as their scales differ
    ///     in direction between tests. A missing main score is not reviewed either.
    [[nodiscard]]
    static std::optional<bool> ReviewScore(const DashboardTestResult& result) noexcept
        {
        if (result.m_goalPassed.has_value())
            {
            return !result.m_goalPassed.value();
            }
        const double score{ GetScore(result) };
        if (!std::isfinite(score))
            {
            return std::nullopt;
            }
        if (HasGradeLevel(result.m_testType))
            {
            return score >= BAD_GRADE_LEVEL;
            }
        if (IsClozeTest(result.m_testType))
            {
            return score < BAD_CLOZE_SCORE;
            }
        if (IsFleschScale(result.m_id))
            {
            return readability::flesch_score_to_difficulty_level(
                       static_cast<size_t>(std::clamp(score, 0.0, 100.0))) >=
                   readability::flesch_difficulty::flesch_fairly_difficult;
            }
        return std::nullopt;
        }

    /// @returns @c true if a test's score should be flagged as difficult.
    /// @param result The test result to review.
    /// @sa ReviewScore().
    [[nodiscard]]
    static bool IsScoreBad(const DashboardTestResult& result) noexcept
        {
        return ReviewScore(result).value_or(false);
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

    /// @brief Summarizes a test's scores across a batch's documents.
    /// @param scores The documents' scores. Invalid (e.g., NaN) scores are skipped.
    /// @returns The scores' summary.
    [[nodiscard]]
    static DashboardScoreSummary SummarizeScores(const std::vector<double>& scores)
        {
        DashboardScoreSummary summary;
        std::vector<double> validScores;
        std::ranges::copy_if(scores, std::back_inserter(validScores),
                             [](const auto score) noexcept { return std::isfinite(score); });
        if (validScores.empty())
            {
            return summary;
            }
        summary.m_count = validScores.size();
        summary.m_mean = statistics::mean(validScores);
        summary.m_median = statistics::median(validScores);
        const auto [minPos, maxPos] = std::ranges::minmax_element(validScores);
        summary.m_min = *minPos;
        summary.m_max = *maxPos;
        return summary;
        }

    /// @returns The number of results that are difficult.
    /// @param results The documents' results for a test.
    /// @sa IsScoreBad().
    [[nodiscard]]
    static size_t CountDifficult(const std::vector<DashboardTestResult>& results)
        {
        return static_cast<size_t>(std::ranges::count_if(results, &IsScoreBad));
        }

    /// @returns A test result's main score: its grade level (if the test has one),
    ///     its predicted cloze score (if the test only has that), or its index score.
    /// @details This is decided by the test's type (rather than by which scores are valid),
    ///     so that a test's results across a batch are never different kinds of scores.
    ///     For example, a document missing its grade level returns NaN here,
    ///     rather than its index score.
    /// @param result The test result.
    [[nodiscard]]
    static double GetScore(const DashboardTestResult& result) noexcept
        {
        if (HasGradeLevel(result.m_testType))
            {
            return result.m_gradeLevel;
            }
        if (IsClozeTest(result.m_testType))
            {
            return result.m_clozeScore;
            }
        return result.m_indexScore;
        }

    /// @returns @c true if the test's main score is a grade level.
    /// @param testType The test's type.
    [[nodiscard]]
    constexpr static bool HasGradeLevel(const readability::readability_test_type testType) noexcept
        {
        return testType == readability::readability_test_type::grade_level ||
               testType == readability::readability_test_type::index_value_and_grade_level ||
               testType ==
                   readability::readability_test_type::grade_level_and_predicted_cloze_score;
        }

    /// @returns @c true if the test's main score is a predicted cloze score.
    /// @param testType The test's type.
    [[nodiscard]]
    constexpr static bool IsClozeTest(const readability::readability_test_type testType) noexcept
        {
        return testType == readability::readability_test_type::predicted_cloze_score;
        }

    /// @brief Selects the hardest documents by a test's results.
    /// @param results The documents' results for a test (all for the same test).
    /// @param count The most documents to select.
    /// @returns The indices into @c results of the hardest documents, from hardest to easiest.
    ///     Ties are kept in document order.
    /// @note Results with an invalid score are skipped. Nothing is selected for index tests
    ///     not on the Flesch scale, as their direction is unknown.
    [[nodiscard]]
    static std::vector<size_t> SelectHardest(const std::vector<DashboardTestResult>& results,
                                             const size_t count)
        {
        if (results.empty())
            {
            return {};
            }

        // the test's type decides which score to sort by (see GetScore())
        // and whether higher is harder
        const auto testType{ results.front().m_testType };
        // index scales differ in direction between tests
        if (!HasGradeLevel(testType) && !IsClozeTest(testType) &&
            !IsFleschScale(results.front().m_id))
            {
            return {};
            }
        const bool higherIsHarder{ HasGradeLevel(testType) };

        std::vector<size_t> hardest;
        for (size_t i = 0; i < results.size(); ++i)
            {
            if (std::isfinite(GetScore(results[i])))
                {
                hardest.push_back(i);
                }
            }
        std::ranges::stable_sort(hardest,
                                 [&results, higherIsHarder](const size_t lhs, const size_t rhs)
                                 {
                                     return higherIsHarder ?
                                                GetScore(results[lhs]) > GetScore(results[rhs]) :
                                                GetScore(results[lhs]) < GetScore(results[rhs]);
                                 });
        hardest.resize(std::min(hardest.size(), count));
        return hardest;
        }

    /// @brief The number of key words shown on the dashboard.
    constexpr static size_t MAX_KEY_WORDS{ 5 };

    /// @brief Selects the most frequent key words from a word list.
    /// @details Only the words that make the cut are read from the list.
    /// @param wordCount The number of words in the list.
    /// @param getFrequency Function that returns the frequency
    ///     (as a @c size_t) of the word at a row.
    /// @param getWord Function that returns the word (as a @c std::wstring) at a row.
    /// @param count The most words to select.
    /// @returns The most frequent words, the same as the other SelectTopKeyWords().
    template<typename FrequencyT, typename WordT>
    [[nodiscard]]
    static std::vector<DashboardKeyWord> SelectTopKeyWords(const size_t wordCount,
                                                           const FrequencyT& getFrequency,
                                                           const WordT& getWord, const size_t count)
        {
        std::vector<size_t> frequencies(wordCount);
        for (size_t i = 0; i < wordCount; ++i)
            {
            frequencies[i] = getFrequency(i);
            }
        const auto cutoff{ top_n_cutoff(frequencies, count) };
        if (!cutoff.has_value())
            {
            return {};
            }
        std::vector<DashboardKeyWord> keyWords;
        for (size_t i = 0; i < wordCount; ++i)
            {
            if (frequencies[i] >= cutoff.value())
                {
                keyWords.push_back({ getWord(i), frequencies[i] });
                }
            }
        return SelectTopKeyWords(std::move(keyWords), count);
        }

    /// @brief Selects the most frequent key words.
    /// @param keyWords The key words and their frequencies.
    /// @param count The most words to select.
    /// @returns The most frequent words, in descending order of frequency.
    ///     Like a race, words tied for the last place are all included,
    ///     so this can return more than @c count words.
    ///     Ties are sorted alphabetically.
    [[nodiscard]]
    static std::vector<DashboardKeyWord> SelectTopKeyWords(std::vector<DashboardKeyWord> keyWords,
                                                           const size_t count)
        {
        if (count == 0)
            {
            return {};
            }
        std::ranges::sort(keyWords,
                          [](const auto& lhs, const auto& rhs)
                          {
                              if (lhs.m_frequency != rhs.m_frequency)
                                  {
                                  return lhs.m_frequency > rhs.m_frequency;
                                  }
                              // ties are alphabetical
                              const auto caseInsensitiveCompare =
                                  string_util::stricmp(lhs.m_word.c_str(), rhs.m_word.c_str());
                              return caseInsensitiveCompare != 0 ? caseInsensitiveCompare < 0 :
                                                                   lhs.m_word < rhs.m_word;
                          });
        if (keyWords.size() > count)
            {
            // keep only the words at least as frequent as the last place
            std::erase_if(keyWords, [lastFrequency = keyWords[count - 1].m_frequency](
                                        const auto& keyWord) noexcept
                          { return keyWord.m_frequency < lastFrequency; });
            }
        return keyWords;
        }

  private:
    /// @returns @c true if the test's difficulty levels are defined by the
    ///     Flesch Reading Ease scale (0-100, the higher the score, the easier to read).
    [[nodiscard]]
    static bool IsFleschScale(const std::wstring_view testId) noexcept
        {
        constexpr std::array<std::wstring_view, 4> FLESCH_SCALE_TESTS{ L"flesch-test", L"amstad",
                                                                       L"farr-jenkins-paterson",
                                                                       L"danielson-bryan-2" };
        return std::ranges::find(FLESCH_SCALE_TESTS, testId) != FLESCH_SCALE_TESTS.cend();
        }
    };

#endif // DASHBOARD_DATA_H
