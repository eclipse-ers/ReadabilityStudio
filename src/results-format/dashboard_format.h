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

#ifndef DASHBOARD_FORMAT_H
#define DASHBOARD_FORMAT_H

#include "../projects/dashboard_data.h"
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <wx/gdicmn.h>
#include <wx/string.h>

/// @brief A count of an issue type (e.g., misspellings) shown on the dashboard.
struct DashboardIssue
    {
    /// @brief The display label.
    wxString m_label;
    /// @brief The number of occurrences.
    size_t m_count{ 0 };
    /// @brief The in-app navigation anchor (see @c NavLink) to the issue's full list.
    wxString m_anchor;
    /// @brief @c true if the issues may not be actual mistakes (e.g., possible misspellings),
    ///     so they are shown as a warning instead of an error.
    bool m_isWarning{ false };
    };

/// @brief A goal's pass/fail status shown on the dashboard.
struct DashboardGoal
    {
    /// @brief The test or statistic's display name.
    wxString m_label;
    /// @brief Whether the goal was met.
    bool m_passed{ true };
    };

/// @brief A graph featured on the dashboard.
struct DashboardGraph
    {
    /// @brief The graph's display name.
    wxString m_label;
    /// @brief The graph's SVG content, without the outer @c \<svg\> element
    ///     (empty if no graph).
    /// @details Inlined (rather than embedded as an image) so that the dashboard's
    ///     stylesheet can adapt its colors to dark mode.
    wxString m_svg;
    /// @brief The size (in DIPs) that the graph was rendered at.
    wxSize m_size;
    /// @brief The navigation anchor (see @c NavLink) to the graph's page.
    wxString m_anchor;
    };

/// @brief Everything shown on the dashboard, gathered from a project.
struct DashboardContent
    {
    /// @brief The project's title (shown in the banner).
    wxString m_title;

    /// @brief Every test's results.
    std::vector<DashboardTestResult> m_testResults;
    /// @brief The indices into @c m_testResults of the featured tests, in ranked order.
    std::vector<size_t> m_featuredTests;

    /// @brief Goal statuses for tests and statistics.
    std::vector<DashboardGoal> m_goals;

    /// @brief The number of words.
    double m_wordCount{ 0 };
    /// @brief The number of sentences.
    double m_sentenceCount{ 0 };
    /// @brief The average number of words per sentence.
    double m_averageSentenceLength{ 0 };
    /// @brief The average number of syllables per word.
    double m_averageSyllablesPerWord{ 0 };
    /// @brief The percentage of words that have three or more syllables.
    double m_complexWordPercentage{ 0 };
    /// @brief The number of overly long sentences.
    double m_difficultSentenceCount{ 0 };

    /// @brief The longest sentence's text (empty if no sentences).
    wxString m_longestSentence;
    /// @brief The longest sentence's 1-based position in the document.
    size_t m_longestSentenceNumber{ 0 };
    /// @brief The longest sentence's word count.
    size_t m_longestSentenceWordCount{ 0 };

    /// @brief Egregious grammar errors (e.g., misspellings, repeated words).
    std::vector<DashboardIssue> m_grammarIssues;
    /// @brief The most frequent key words, in descending order of frequency.
    std::vector<DashboardKeyWord> m_keyWords;

    /// @brief Each sentence's word count, in document order.
    std::vector<double> m_sentenceLengths;
    /// @brief Sentences longer than this are considered difficult.
    double m_difficultSentenceLength{ 0 };

    /// @brief The featured readability graph.
    DashboardGraph m_readabilityGraph;
    /// @brief The featured statistical graph (e.g., syllable counts).
    DashboardGraph m_statisticalGraph;
    };

/// @brief A document in a batch, as shown on the dashboard.
struct BatchDashboardDocument
    {
    /// @brief The document's file name.
    wxString m_label;
    /// @brief Every test's results for the document.
    std::vector<DashboardTestResult> m_testResults;
    /// @brief Whether the document misses any of its test or statistics goals.
    bool m_missedGoal{ false };
    };

/// @brief How many documents in a batch miss a goal.
struct BatchDashboardGoal
    {
    /// @brief The test or statistic's display name.
    wxString m_label;
    /// @brief The number of documents that miss the goal.
    size_t m_missedCount{ 0 };
    };

/// @brief Everything shown on a batch project's dashboard.
struct BatchDashboardContent
    {
    /// @brief The project's title (shown in the banner).
    wxString m_title;

    /// @brief The documents that were loaded successfully.
    std::vector<BatchDashboardDocument> m_documents;
    /// @brief The IDs of the featured tests, in ranked order.
    std::vector<std::wstring> m_featuredTests;

    /// @brief The goals set for the batch.
    std::vector<BatchDashboardGoal> m_goals;

    /// @brief The total number of words.
    double m_wordCount{ 0 };
    /// @brief The total number of sentences.
    double m_sentenceCount{ 0 };
    /// @brief The total number of syllables.
    double m_syllableCount{ 0 };
    /// @brief The total number of words that have three or more syllables.
    double m_complexWordCount{ 0 };

    /// @brief Egregious grammar errors (e.g., misspellings, repeated words).
    std::vector<DashboardIssue> m_grammarIssues;
    /// @brief The most frequent key words, in descending order of frequency.
    std::vector<DashboardKeyWord> m_keyWords;

    /// @brief The featured readability graph.
    DashboardGraph m_readabilityGraph;
    /// @brief The distribution of the first featured test's scores (e.g., a box plot).
    DashboardGraph m_distributionGraph;
    };

/// @brief Formats a project's results into the dashboard's HTML.
class DashboardFormat
    {
  public:
    /// @returns The dashboard formatted as a full HTML page.
    /// @param content The dashboard's content.
    /// @param themeCssFile The user-selected report theme CSS file.
    [[nodiscard]]
    static wxString FormatDashboard(const DashboardContent& content, const wxString& themeCssFile);

    /// @returns A batch project's dashboard formatted as a full HTML page.
    /// @param content The dashboard's content.
    /// @param themeCssFile The user-selected report theme CSS file.
    [[nodiscard]]
    static wxString FormatBatchDashboard(const BatchDashboardContent& content,
                                         const wxString& themeCssFile);

    /// @brief The number of documents listed as the hardest in a batch.
    constexpr static size_t MAX_HARDEST_DOCUMENTS{ 5 };
    /// @brief The most key words listed (when there are ties for the last place).
    constexpr static size_t MAX_KEY_WORDS_SHOWN{ 10 };

    /// @returns A navigation anchor (e.g., a @c NavLink constant) as a string.
    /// @param anchor The anchor to convert.
    [[nodiscard]]
    static wxString ToAnchor(const std::wstring_view anchor)
        {
        return { anchor.data(), anchor.length() };
        }

    /// @brief The maximum number of bars in the sentence-length strip.
    /// @details Longer documents are binned, with each bar showing its bin's
    ///     longest sentence.
    constexpr static size_t MAX_SENTENCE_BARS{ 300 };
    /// @brief The width of the inline SVG charts' coordinate space.
    constexpr static double CHART_WIDTH{ 600 };
    /// @brief The height of the sentence-length strip's coordinate space.
    constexpr static double CHART_HEIGHT{ 60 };

  private:
    /// @returns The opening of a card (closed with @c \</div\>), whose title links to @c anchor.
    /// @details The link is stretched across the card (via CSS), so the whole card is clickable.
    ///     It is on the title (rather than the card being a link) so that when links are
    ///     stripped (e.g., when exporting), the card itself is left intact.
    /// @param title The card's title.
    /// @param anchor The navigation anchor (see @c NavLink) that the card links to.
    [[nodiscard]]
    static wxString FormatLinkedCardStart(const wxString& title, const wxString& anchor);
    [[nodiscard]]
    static wxString FormatBanner(const DashboardContent& content);
    [[nodiscard]]
    static wxString FormatTopScores(const DashboardContent& content);
    [[nodiscard]]
    static wxString FormatTopScore(const DashboardTestResult& result);
    /// @returns Whether a test result is one of the featured tests.
    [[nodiscard]]
    static bool IsFeaturedTest(const DashboardContent& content,
                               const DashboardTestResult& result) noexcept;
    [[nodiscard]]
    static wxString FormatStatistics(const DashboardContent& content);
    /// @returns A tile in a statistics card.
    [[nodiscard]]
    static wxString FormatStatistic(const wxString& value, const wxString& label);
    [[nodiscard]]
    static wxString FormatBigStatistic(const wxString& title, const wxString& value,
                                       const wxString& label);
    [[nodiscard]]
    static wxString FormatGoals(const DashboardContent& content);
    [[nodiscard]]
    static wxString FormatScoreSpread(const DashboardContent& content);
    [[nodiscard]]
    static wxString FormatLongestSentence(const DashboardContent& content);
    [[nodiscard]]
    static wxString FormatGrammarIssues(const std::vector<DashboardIssue>& issues);
    [[nodiscard]]
    static wxString FormatKeyWords(const std::vector<DashboardKeyWord>& keyWords);
    /// @returns The grammar issues, with the key words stacked under them.
    [[nodiscard]]
    static wxString FormatWordCards(const std::vector<DashboardIssue>& issues,
                                    const std::vector<DashboardKeyWord>& keyWords);
    [[nodiscard]]
    static wxString FormatSentenceStrip(const DashboardContent& content);
    [[nodiscard]]
    static wxString FormatGraph(const DashboardGraph& graph);

    // batch cards
    /// @returns The documents' results for a test, along with the documents' indices.
    [[nodiscard]]
    static std::pair<std::vector<DashboardTestResult>, std::vector<size_t>>
    GetBatchTestResults(const BatchDashboardContent& content, const std::wstring& testId);
    [[nodiscard]]
    static wxString FormatBatchTopScores(const BatchDashboardContent& content);
    [[nodiscard]]
    static wxString FormatBatchTopScore(const BatchDashboardContent& content,
                                        const std::wstring& testId);
    [[nodiscard]]
    static wxString FormatBatchStatistics(const BatchDashboardContent& content);
    [[nodiscard]]
    static wxString FormatBatchGoals(const BatchDashboardContent& content);
    [[nodiscard]]
    static wxString FormatHardestDocuments(const BatchDashboardContent& content);

    /// @returns The score to feature for a test result (grade level, then cloze, then index).
    [[nodiscard]]
    static double GetFeaturedScore(const DashboardTestResult& result) noexcept;
    /// @returns @c text encoded for display in HTML.
    [[nodiscard]]
    static wxString Encode(const wxString& text);
    /// @returns A number formatted for display.
    [[nodiscard]]
    static wxString FormatNumber(const double value, const int precision);
    };

#endif // DASHBOARD_FORMAT_H
