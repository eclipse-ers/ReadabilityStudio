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

#include "dashboard_format.h"
#include "../Wisteria-Dataviz/src/import/html_encode.h"
#include "../Wisteria-Dataviz/src/math/safe_math.h"
#include "../Wisteria-Dataviz/src/reporting/htmldashboardprintout.h"
#include "../projects/project_navigation_links.h"
#include "../readability/grade_scales.h"
#include "project_report_format.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <ranges>
#include <wx/numformatter.h>

//------------------------------------------------
wxString DashboardFormat::FormatDashboard(const DashboardContent& content,
                                          const wxString& themeCssFile)
    {
    // the dashboard layout goes on top of the theme, so that it can use the theme's colors
    wxString html = ProjectReportFormat::FormatHtmlReportStart(
        wxString::Format( // TRANSLATORS: %s is the project name
            _(L"Dashboard [%s]"), Encode(content.m_title)),
        themeCssFile,
        ProjectReportFormat::GetThemeCss(_DT(L"masthead.css")) + L"\n" +
            ProjectReportFormat::GetThemeCss(_DT(L"dashboard.css")));

    html += L"\n<div class='dashboard'>";
    html += FormatBanner(content);

    // the featured scores share a row with the graph that plots them,
    // or go side by side if there is no graph
    const wxString readabilityGraph{ FormatGraph(content.m_readabilityGraph) };
    html += readabilityGraph.empty() ? L"\n<div class='dash-grid dash-top dash-top-no-graph'>" :
                                       L"\n<div class='dash-grid dash-top'>";
    html += FormatTopScores(content);
    html += readabilityGraph;
    html += L"\n</div>";

    html += FormatScoreSpread(content);

    html += L"\n<div class='dash-grid dash-stats-row'>";
    html += FormatBigStatistic(_(L"Average Sentence Length"),
                               FormatNumber(content.m_averageSentenceLength, 1),
                               _(L"words per sentence"));
    html += FormatBigStatistic(_(L"Average Word Length"),
                               FormatNumber(content.m_averageSyllablesPerWord, 1),
                               _(L"syllables per word"));
    html += FormatStatistics(content);
    html += L"\n</div>";

    html += FormatGoals(content);

    html += FormatLongestSentence(content);
    html += FormatSentenceStrip(content);

    html += L"\n<div class='dash-grid'>";
    html += FormatGraph(content.m_statisticalGraph);
    html += FormatWordCards(content.m_grammarIssues, content.m_keyWords);
    html += L"\n</div>";

    if (!content.m_readabilityGraph.m_svg.empty() || !content.m_statisticalGraph.m_svg.empty())
        {
        // tags black or white text drawn on colored shapes (e.g., pie slice labels),
        // so that the stylesheet leaves them as painted in dark mode
        html += L"\n<script>" + Wisteria::HtmlDashboardPrintout::GetDashboardScriptInk() +
                L"\n  document.querySelectorAll('svg.dash-graph').forEach(function(svg) {"
                "\n    try { tagInk({ svg: svg }); } catch (e) {}"
                "\n  });"
                "\n</script>";
        }

    html += L"\n</div>";
    html += ProjectReportFormat::FormatHtmlReportEnd();

    return NavLink::AnchorsToExplanationScheme(html);
    }

//------------------------------------------------
wxString DashboardFormat::FormatBatchDashboard(const BatchDashboardContent& content,
                                               const wxString& themeCssFile)
    {
    // the dashboard layout goes on top of the theme, so that it can use the theme's colors
    wxString html = ProjectReportFormat::FormatHtmlReportStart(
        wxString::Format( // TRANSLATORS: %s is the project name
            _(L"Dashboard [%s]"), Encode(content.m_title)),
        themeCssFile,
        ProjectReportFormat::GetThemeCss(_DT(L"masthead.css")) + L"\n" +
            ProjectReportFormat::GetThemeCss(_DT(L"dashboard.css")));

    html += L"\n<div class='dashboard'>";
    // the stylesheet picks whether the masthead or the simpler banner is shown
    html += L"\n" + ProjectReportFormat::FormatMasthead(content.m_title) +
            L"\n<div class='dash-hero'>\n<h1>" + Encode(content.m_title) + L"</h1>\n</div>";

    // the featured scores share a row with the readability graph,
    // or go side by side if there is no graph
    const wxString readabilityGraph{ FormatGraph(content.m_readabilityGraph) };
    html += readabilityGraph.empty() ? L"\n<div class='dash-grid dash-top dash-top-no-graph'>" :
                                       L"\n<div class='dash-grid dash-top'>";
    html += FormatBatchTopScores(content);
    html += readabilityGraph;
    html += L"\n</div>";

    html += L"\n<div class='dash-grid dash-stats-row'>";
    html += FormatBigStatistic(_(L"Documents"),
                               FormatNumber(static_cast<double>(content.m_documents.size()), 0),
                               _(L"analyzed"));
    html += FormatBigStatistic(
        _(L"Average Sentence Length"),
        FormatNumber(safe_divide(content.m_wordCount, content.m_sentenceCount), 1),
        _(L"words per sentence"));
    html += FormatBatchStatistics(content);
    html += L"\n</div>";

    html += FormatBatchGoals(content);

    html += L"\n<div class='dash-grid'>";
    html += FormatHardestDocuments(content);
    html += FormatGraph(content.m_distributionGraph);
    html += L"\n</div>";

    // the grammar issues and key words go side by side
    const wxString wordCards{ FormatGrammarIssues(content.m_grammarIssues) +
                              FormatKeyWords(content.m_keyWords) };
    if (!wordCards.empty())
        {
        html += L"\n<div class='dash-grid'>" + wordCards + L"\n</div>";
        }

    if (!content.m_readabilityGraph.m_svg.empty() || !content.m_distributionGraph.m_svg.empty())
        {
        // tags black or white text drawn on colored shapes,
        // so that the stylesheet leaves them as painted in dark mode
        html += L"\n<script>" + Wisteria::HtmlDashboardPrintout::GetDashboardScriptInk() +
                L"\n  document.querySelectorAll('svg.dash-graph').forEach(function(svg) {"
                "\n    try { tagInk({ svg: svg }); } catch (e) {}"
                "\n  });"
                "\n</script>";
        }

    html += L"\n</div>";
    html += ProjectReportFormat::FormatHtmlReportEnd();

    return NavLink::AnchorsToExplanationScheme(html);
    }

//------------------------------------------------
std::pair<std::vector<DashboardTestResult>, std::vector<size_t>>
DashboardFormat::GetBatchTestResults(const BatchDashboardContent& content,
                                     const std::wstring& testId)
    {
    std::vector<DashboardTestResult> results;
    std::vector<size_t> documentIndices;
    for (size_t i = 0; i < content.m_documents.size(); ++i)
        {
        const auto& testResults = content.m_documents[i].m_testResults;
        const auto resultPos = std::ranges::find(testResults, testId, &DashboardTestResult::m_id);
        if (resultPos != testResults.cend())
            {
            results.push_back(*resultPos);
            documentIndices.push_back(i);
            }
        }
    return { std::move(results), std::move(documentIndices) };
    }

//------------------------------------------------
wxString DashboardFormat::FormatBatchTopScores(const BatchDashboardContent& content)
    {
    wxString scoreCards;
    for (const auto& testId : content.m_featuredTests)
        {
        scoreCards += FormatBatchTopScore(content, testId);
        }
    if (scoreCards.empty())
        {
        return L"\n<div class='dash-card'><h2 class='dash-card-title'>" + _(L"Readability Score") +
               L"</h2><div class='dash-caption'>" + _(L"No test results are in the batch.") +
               L"</div></div>";
        }
    return L"\n<div class='dash-stack'>" + scoreCards + L"\n</div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatBatchTopScore(const BatchDashboardContent& content,
                                              const std::wstring& testId)
    {
    const auto results = GetBatchTestResults(content, testId).first;
    if (results.empty())
        {
        return {};
        }

    // the same kind of score is used for every document, so that (e.g.) a document missing
    // its grade level doesn't have its index score mixed in with the others' grade levels
    std::vector<double> scores;
    std::ranges::transform(results, std::back_inserter(scores), &DashboardData::GetScore);
    const auto summary = DashboardData::SummarizeScores(scores);

    const bool isGrade{ DashboardData::HasGradeLevel(results.front().m_testType) };
    const bool isCloze{ DashboardData::IsClozeTest(results.front().m_testType) };
    const auto formatScore = [isCloze](const double score)
    {
        if (!std::isfinite(score))
            {
            return wxString{ L"&mdash;" };
            }
        return isCloze ?
                   /* TRANSLATORS: Percentage value (%s) and % symbol (%%).
                      '%%' can be changed and/or moved elsewhere in the string. */
                   wxString::Format(_(L"%s%%"), FormatNumber(score, 0)) :
                   FormatNumber(score, 1);
    };

    const wxString scoreTypeLabel = isGrade ? _(L"Mean grade level") :
                                    isCloze ? _(L"Mean predicted cloze score") :
                                              _(L"Mean index score");

    // the mean isn't colored, as goals are reviewed per document (not against the mean);
    // instead, how many documents are difficult is shown (if they can be reviewed)
    wxString difficultText;
    if (std::ranges::any_of(results, [](const auto& result)
                            { return DashboardData::ReviewScore(result).has_value(); }))
        {
        const size_t difficultCount = DashboardData::CountDifficult(results);
        difficultText =
            (difficultCount == 0) ?
                // TRANSLATORS: the %s are opening and closing HTML tags
                wxString::Format(_(L"%s✔ No documents are difficult%s"),
                                 L"<span class='dash-goal-status dash-good'>", L"</span>") :
                L"<span class='dash-goal-status dash-bad'>" +
                    wxString::Format(
                        // TRANSLATORS: %s are the number of difficult documents
                        // and the number of documents
                        _(L"⚠ Difficult documents: %s of %s"),
                        FormatNumber(static_cast<double>(difficultCount), 0),
                        FormatNumber(static_cast<double>(results.size()), 0)) +
                    L"</span>";
        }

    return FormatLinkedCardStart(_(L"Readability Score"), ToAnchor(NavLink::ReadabilityScores)) +
           wxString::Format(L"<div class='dash-big-number'>%s</div>"
                            "<div class='dash-big-label'>%s</div>"
                            "<div class='dash-caption'>%s</div>"
                            "<div class='dash-caption'>%s</div>%s</div>",
                            formatScore(summary.m_mean), Encode(results.front().m_name),
                            scoreTypeLabel,
                            wxString::Format(
                                // TRANSLATORS: %s are the median, lowest, and highest scores
                                _(L"Median %s, ranging from %s to %s"),
                                formatScore(summary.m_median), formatScore(summary.m_min),
                                formatScore(summary.m_max)),
                            difficultText);
    }

//------------------------------------------------
wxString DashboardFormat::FormatBatchStatistics(const BatchDashboardContent& content)
    {
    return FormatLinkedCardStart(_(L"Key Statistics"), ToAnchor(NavLink::StatisticsReport)) +
           L"<div class='dash-stats'>" +
           FormatStatistic(FormatNumber(content.m_wordCount, 0), _(L"Words")) +
           FormatStatistic(
               FormatNumber(safe_divide(content.m_wordCount,
                                        static_cast<double>(content.m_documents.size())),
                            0),
               _(L"Words per document")) +
           FormatStatistic(
               FormatNumber(safe_divide(content.m_syllableCount, content.m_wordCount), 1),
               _(L"Syllables per word")) +
           FormatStatistic(
               wxString::Format(
                   /* TRANSLATORS: Percentage value (%s) and % symbol (%%).
                      '%%' can be changed and/or moved elsewhere in the string. */
                   _(L"%s%%"), FormatNumber(DashboardData::Percentage(content.m_complexWordCount,
                                                                      content.m_wordCount),
                                            0)),
               _(L"Complex (3+ syllable) words")) +
           L"</div></div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatBatchGoals(const BatchDashboardContent& content)
    {
    if (content.m_goals.empty())
        {
        return {};
        }

    wxString chips;
    for (const auto& goal : content.m_goals)
        {
        chips += (goal.m_missedCount == 0) ?
                     L"<span class='dash-chip dash-good'>" +
                         wxString::Format(_DT(L"✔ %s"), Encode(goal.m_label)) + L"</span>" :
                     L"<span class='dash-chip dash-bad'>" +
                         wxString::Format(
                             // TRANSLATORS: first %s is the goal's name,
                             // second is the number of documents
                             wxPLURAL(L"⚠ %s (missed by %s document)",
                                      L"⚠ %s (missed by %s documents)", goal.m_missedCount),
                             Encode(goal.m_label),
                             FormatNumber(static_cast<double>(goal.m_missedCount), 0)) +
                         L"</span>";
        }

    const auto missedCount = static_cast<size_t>(
        std::ranges::count_if(content.m_documents, &BatchDashboardDocument::m_missedGoal));
    const wxString summary =
        (missedCount == 0) ? _(L"All documents meet their goals.") :
                             wxString::Format(
                                 // TRANSLATORS: %s are the number of documents missing a goal
                                 // and the number of documents
                                 _(L"Documents missing a goal: %s of %s"),
                                 FormatNumber(static_cast<double>(missedCount), 0),
                                 FormatNumber(static_cast<double>(content.m_documents.size()), 0));

    return FormatLinkedCardStart(_(L"Goals"), ToAnchor(NavLink::ReadabilityGoals)) +
           L"<div class='dash-caption'>" + summary + L"</div><div class='dash-goals'>" + chips +
           L"</div></div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatHardestDocuments(const BatchDashboardContent& content)
    {
    if (content.m_featuredTests.empty())
        {
        return {};
        }
    const auto [results, documentIndices] =
        GetBatchTestResults(content, content.m_featuredTests.front());
    const auto hardest = DashboardData::SelectHardest(results, MAX_HARDEST_DOCUMENTS);
    if (hardest.empty())
        {
        return {};
        }

    // the same kind of score that the documents were ranked by
    const bool isCloze{ DashboardData::IsClozeTest(results.front().m_testType) };
    wxString items;
    for (const auto resultIndex : hardest)
        {
        const auto& result = results[resultIndex];
        const auto& document = content.m_documents[documentIndices[resultIndex]];
        const wxString scoreText =
            isCloze ?
                /* TRANSLATORS: Percentage value (%s) and % symbol (%%).
                   '%%' can be changed and/or moved elsewhere in the string. */
                wxString::Format(_(L"%s%%"), FormatNumber(DashboardData::GetScore(result), 0)) :
                FormatNumber(DashboardData::GetScore(result), 1);
        items += wxString::Format(
            L"<li><span class='dash-doc-label'>%s%s</span>"
            "<span class='dash-count%s'>%s</span></li>",
            Encode(document.m_label),
            document.m_missedGoal ? L" <span class='dash-goal-status dash-bad' title='" +
                                        Encode(_(L"Misses a goal")) + L"'>⚠</span>" :
                                    wxString{},
            DashboardData::IsScoreBad(result) ? L" dash-bad" : L"", scoreText);
        }

    return FormatLinkedCardStart(_(L"Hardest Documents"), ToAnchor(NavLink::ReadabilityScores)) +
           L"<ul class='dash-list'>" + items + L"</ul><div class='dash-caption'>" +
           wxString::Format(
               // TRANSLATORS: %s is a test's name
               _(L"Ranked by %s."), Encode(results.front().m_name)) +
           L"</div></div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatLinkedCardStart(const wxString& title, const wxString& anchor)
    {
    // the href must come first in the tag, as that is what hyperlink stripping looks for
    return wxString::Format(L"\n<div class='dash-card'><h2 class='dash-card-title'>"
                            "<a href=\"#%s\" class='dash-card-link'>%s</a></h2>",
                            anchor, Encode(title));
    }

//------------------------------------------------
wxString DashboardFormat::FormatBanner(const DashboardContent& content)
    {
    // the masthead is shown in the app, but the "Export All" report already has one at the top,
    // so the simpler banner is shown there instead (the stylesheet picks which one to show)
    return L"\n" + ProjectReportFormat::FormatMasthead(content.m_title) +
           L"\n<div class='dash-hero'>\n<h1>" + Encode(content.m_title) + L"</h1>\n</div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatTopScores(const DashboardContent& content)
    {
    if (content.m_testResults.empty())
        {
        return L"\n<div class='dash-card'><h2 class='dash-card-title'>" + _(L"Readability Score") +
               L"</h2><div class='dash-caption'>" + _(L"No tests are currently in the project.") +
               L"</div></div>";
        }

    // if none of the user's preferred tests are in the project, then don't feature any
    wxString scoreCards;
    for (const auto featuredIndex : content.m_featuredTests)
        {
        if (featuredIndex < content.m_testResults.size())
            {
            scoreCards += FormatTopScore(content.m_testResults[featuredIndex]);
            }
        }
    return scoreCards.empty() ? wxString{} :
                                L"\n<div class='dash-stack'>" + scoreCards + L"\n</div>";
    }

//------------------------------------------------
bool DashboardFormat::IsFeaturedTest(const DashboardContent& content,
                                     const DashboardTestResult& result) noexcept
    {
    return std::ranges::any_of(content.m_featuredTests,
                               [&content, &result](const auto featuredIndex)
                               {
                                   return featuredIndex < content.m_testResults.size() &&
                                          &content.m_testResults[featuredIndex] == &result;
                               });
    }

//------------------------------------------------
wxString DashboardFormat::FormatTopScore(const DashboardTestResult& result)
    {
    const double score = GetFeaturedScore(result);
    const bool isGrade = std::isfinite(result.m_gradeLevel);
    const bool isCloze = !isGrade && std::isfinite(result.m_clozeScore);

    const wxString scoreTypeLabel = isGrade ? _(L"Grade level") :
                                    isCloze ? _(L"Predicted cloze score") :
                                              _(L"Index score");
    const wxString scoreText =
        !std::isfinite(score) ? wxString{ L"&mdash;" } :
        isCloze ?
            /* TRANSLATORS: Percentage value (%s) and % symbol (%%).
               '%%' can be changed and/or moved elsewhere in the string. */
            wxString::Format(_(L"%s%%"), FormatNumber(score, 0)) :
            FormatNumber(score, 1);

    wxString goalText;
    if (result.m_goalPassed.has_value())
        {
        goalText = result.m_goalPassed.value() ?
                       // TRANSLATORS: the %s are opening and closing HTML tags
                       wxString::Format(_(L"%s✔ Meets goal%s"),
                                        L"<span class='dash-goal-status dash-good'>", L"</span>") :
                       // TRANSLATORS: the %s are opening and closing HTML tags
                       wxString::Format(_(L"%s⚠ Does not meet goal%s"),
                                        L"<span class='dash-goal-status dash-bad'>", L"</span>");
        }

    // scores without a goal or default threshold use the normal text color
    const auto isBad = DashboardData::ReviewScore(result);
    const wxString scoreClass = !isBad.has_value() ? wxString{} :
                                isBad.value()      ? wxString{ L" dash-bad" } :
                                                     wxString{ L" dash-good" };

    return FormatLinkedCardStart(_(L"Readability Score"), ToAnchor(NavLink::ReadabilityScores)) +
           wxString::Format(L"<div class='dash-big-number%s'>%s</div>"
                            "<div class='dash-big-label'>%s</div>"
                            "<div class='dash-caption'>%s</div>%s</div>",
                            scoreClass, scoreText, Encode(result.m_name), scoreTypeLabel, goalText);
    }

//------------------------------------------------
wxString DashboardFormat::FormatStatistics(const DashboardContent& content)
    {
    return FormatLinkedCardStart(_(L"Key Statistics"), ToAnchor(NavLink::StatisticsReport)) +
           L"<div class='dash-stats'>" +
           FormatStatistic(FormatNumber(content.m_wordCount, 0), _(L"Words")) +
           FormatStatistic(FormatNumber(content.m_sentenceCount, 0), _(L"Sentences")) +
           FormatStatistic(wxString::Format(
                               /* TRANSLATORS: Percentage value (%s) and % symbol (%%).
                                  '%%' can be changed and/or moved elsewhere in the string. */
                               _(L"%s%%"), FormatNumber(content.m_complexWordPercentage, 0)),
                           _(L"Complex (3+ syllable) words")) +
           FormatStatistic(FormatNumber(content.m_difficultSentenceCount, 0),
                           _(L"Difficult sentences")) +
           L"</div></div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatStatistic(const wxString& value, const wxString& label)
    {
    return L"<div class='dash-stat'><span class='dash-stat-value'>" + value +
           L"</span><span class='dash-stat-label'>" + label + L"</span></div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatBigStatistic(const wxString& title, const wxString& value,
                                             const wxString& label)
    {
    return FormatLinkedCardStart(title, ToAnchor(NavLink::StatisticsReport)) +
           wxString::Format(L"<div class='dash-big-number dash-medium'>%s</div>"
                            "<div class='dash-caption'>%s</div></div>",
                            value, Encode(label));
    }

//------------------------------------------------
wxString DashboardFormat::FormatGoals(const DashboardContent& content)
    {
    if (content.m_goals.empty())
        {
        return {};
        }

    wxString chips;
    for (const auto& goal : content.m_goals)
        {
        chips += wxString::Format(
            L"<span class='dash-chip %s'>%s</span>", goal.m_passed ? L"dash-good" : L"dash-bad",
            wxString::Format(goal.m_passed ? _DT(L"✔ %s") : _DT(L"⚠ %s"), Encode(goal.m_label)));
        }

    return FormatLinkedCardStart(_(L"Goals"), ToAnchor(NavLink::ReadabilityGoals)) +
           L"<div class='dash-goals'>" + chips + L"</div></div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatScoreSpread(const DashboardContent& content)
    {
    // only grade levels share a common scale
    std::vector<const DashboardTestResult*> gradeResults;
    for (const auto& result : content.m_testResults)
        {
        if (std::isfinite(result.m_gradeLevel))
            {
            gradeResults.push_back(&result);
            }
        }
    if (gradeResults.size() < 2)
        {
        return {};
        }

    const auto [minResult, maxResult] =
        std::ranges::minmax_element(gradeResults, [](const auto* lhs, const auto* rhs)
                                    { return lhs->m_gradeLevel < rhs->m_gradeLevel; });
    // the scale covers every possible grade level, so that it is consistent between projects
    constexpr static double CHART_MARGIN{ 10 };
    const auto toX = [](const double grade)
    {
        return CHART_MARGIN +
               safe_divide(grade - readability::MIN_K12_PLUS_GRADE,
                           readability::MAX_K12_PLUS_GRADE - readability::MIN_K12_PLUS_GRADE) *
                   (CHART_WIDTH - (CHART_MARGIN * 2));
    };

    wxString svg = wxString::Format(
        L"<svg class='dash-svg' viewBox='0 0 %d 64' role='img' aria-label='%s'>"
        "<rect class='dash-spread-track' x='%.1f' y='22' width='%.1f' height='8' rx='4'/>"
        "<rect class='dash-spread-range' x='%.1f' y='22' width='%.1f' height='8' rx='4'/>",
        static_cast<int>(CHART_WIDTH), _(L"Range of grade-level scores"), CHART_MARGIN,
        CHART_WIDTH - (CHART_MARGIN * 2), toX((*minResult)->m_gradeLevel),
        std::max(toX((*maxResult)->m_gradeLevel) - toX((*minResult)->m_gradeLevel), 8.0));

    // the ends of the scale
    svg += wxString::Format(L"<text x='%.1f' y='14'>%s</text>"
                            "<text x='%.1f' y='14' text-anchor='end'>%s</text>",
                            CHART_MARGIN, FormatNumber(readability::MIN_K12_PLUS_GRADE, 0),
                            CHART_WIDTH - CHART_MARGIN,
                            FormatNumber(readability::MAX_K12_PLUS_GRADE, 0));

    // reference line for the difficulty threshold (drawn beneath the dots)
    svg += wxString::Format(
        L"<line class='dash-threshold' x1='%.1f' y1='8' x2='%.1f' y2='44'>"
        "<title>%s</title></line>",
        toX(DashboardData::BAD_GRADE_LEVEL), toX(DashboardData::BAD_GRADE_LEVEL),
        wxString::Format(
            // TRANSLATORS: %s is a grade level
            _(L"Difficult (grade %s and above)"), FormatNumber(DashboardData::BAD_GRADE_LEVEL, 0)));

    for (const auto* result : gradeResults)
        {
        svg += wxString::Format(L"<circle class='dash-spread-marker%s' cx='%.1f' cy='26' r='%d'>"
                                "<title>%s: %s</title></circle>",
                                DashboardData::IsScoreBad(*result) ? L" dash-bad" : L"",
                                toX(result->m_gradeLevel), IsFeaturedTest(content, *result) ? 9 : 5,
                                Encode(result->m_name), FormatNumber(result->m_gradeLevel, 1));
        }
    svg += wxString::Format(
        L"<text x='%.1f' y='58'>%s</text>"
        "<text x='%.1f' y='58' text-anchor='end'>%s</text></svg>",
        CHART_MARGIN,
        FormatNumber((*minResult)->m_gradeLevel, 1) + L" (" + Encode((*minResult)->m_name) + L")",
        CHART_WIDTH - CHART_MARGIN,
        FormatNumber((*maxResult)->m_gradeLevel, 1) + L" (" + Encode((*maxResult)->m_name) + L")");

    return FormatLinkedCardStart(_(L"Grade Level Range"), ToAnchor(NavLink::ReadabilityScores)) +
           svg + L"<div class='dash-caption'>" +
           wxString::Format(
               // TRANSLATORS: %s is the grade level where scores are considered difficult
               _(L"Each dot is a test. The large dots are the featured scores. "
                 "The dotted line is grade %s, where scores are considered difficult."),
               FormatNumber(DashboardData::BAD_GRADE_LEVEL, 0)) +
           L"</div></div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatLongestSentence(const DashboardContent& content)
    {
    if (content.m_longestSentence.empty())
        {
        return {};
        }

    return FormatLinkedCardStart(_(L"Longest Sentence"), ToAnchor(NavLink::DifficultSentences)) +
           wxString::Format(
               L"<blockquote class='dash-quote'>%s</blockquote>"
               "<div class='dash-caption'>%s</div></div>",
               Encode(content.m_longestSentence),
               wxString::Format(
                   // TRANSLATORS: first %s is the sentence number, second is the number of words
                   wxPLURAL(L"Sentence #%s (%s word)", L"Sentence #%s (%s words)",
                            content.m_longestSentenceWordCount),
                   FormatNumber(static_cast<double>(content.m_longestSentenceNumber), 0),
                   FormatNumber(static_cast<double>(content.m_longestSentenceWordCount), 0)));
    }

//------------------------------------------------
wxString DashboardFormat::FormatGrammarIssues(const std::vector<DashboardIssue>& issues)
    {
    // no grammar checks are enabled, so there is nothing to report
    if (issues.empty())
        {
        return {};
        }

    wxString items;
    for (const auto& issue : issues)
        {
        if (issue.m_count == 0)
            {
            continue;
            }
        items += wxString::Format(
            L"<li><a href=\"#%s\">%s</a><span class='dash-count dash-bad'>%s</span></li>",
            issue.m_anchor, Encode(issue.m_label),
            FormatNumber(static_cast<double>(issue.m_count), 0));
        }

    return wxString::Format(L"\n<div class='dash-card'><h2 class='dash-card-title'>%s</h2>%s</div>",
                            _(L"Grammar Errors"),
                            items.empty() ?
                                // TRANSLATORS: the %s are opening and closing HTML tags
                                wxString::Format(_(L"%s✔ No grammar errors found.%s"),
                                                 L"<div class='dash-empty'>", L"</div>") :
                                L"<ul class='dash-list'>" + items + L"</ul>");
    }

//------------------------------------------------
wxString DashboardFormat::FormatKeyWords(const std::vector<DashboardKeyWord>& keyWords)
    {
    if (keyWords.empty())
        {
        return {};
        }

    // words tied for the last place are all included,
    // so mark them and explain why there are extra words
    const bool hasTies{ keyWords.size() > DashboardData::MAX_KEY_WORDS };
    const size_t tiedFrequency{ hasTies ? keyWords[DashboardData::MAX_KEY_WORDS - 1].m_frequency :
                                          0 };
    const wxString tieMark{ L"<sup class='dash-tie-mark'>†</sup>" };

    wxString items;
    for (const auto& keyWord : keyWords | std::views::take(MAX_KEY_WORDS_SHOWN))
        {
        items += wxString::Format(
            L"<li><span class='dash-doc-label'>%s%s</span></li>", Encode(keyWord.m_word),
            (hasTies && keyWord.m_frequency == tiedFrequency) ? tieMark : wxString{});
        }
    if (keyWords.size() > MAX_KEY_WORDS_SHOWN)
        {
        items += L"<li><span class='dash-caption'>…</span></li>";
        }

    wxString html = FormatLinkedCardStart(_(L"Key Words"), ToAnchor(NavLink::KeyWords)) +
                    L"<ul class='dash-list'>" + items + L"</ul>";
    if (hasTies)
        {
        // the ordinal is part of the translatable text, as it differs between languages
        static_assert(DashboardData::MAX_KEY_WORDS == 5,
                      "Update the ties footnote's place to match the number of key words.");
        html += L"<div class='dash-footnote'>" + tieMark +
                // TRANSLATORS: <sup> and </sup> are HTML tags for superscripting
                // the ordinal suffix of "5th"
                _(L"Tied for 5<sup>th</sup> place") + L"</div>";
        }
    return html + L"</div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatWordCards(const std::vector<DashboardIssue>& issues,
                                          const std::vector<DashboardKeyWord>& keyWords)
    {
    const wxString cards{ FormatGrammarIssues(issues) + FormatKeyWords(keyWords) };
    return cards.empty() ? wxString{} : L"\n<div class='dash-stack'>" + cards + L"\n</div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatSentenceStrip(const DashboardContent& content)
    {
    if (content.m_sentenceLengths.size() < 2)
        {
        return {};
        }

    const size_t sentenceCount = content.m_sentenceLengths.size();
    const size_t barCount = std::min(sentenceCount, MAX_SENTENCE_BARS);
    const double maxLength = std::max(*std::ranges::max_element(content.m_sentenceLengths),
                                      content.m_difficultSentenceLength);
    if (maxLength <= 0)
        {
        return {};
        }

    const double barWidth = safe_divide(CHART_WIDTH, static_cast<double>(barCount));

    wxString svg =
        wxString::Format(L"<svg class='dash-svg' viewBox='0 0 %d %d' preserveAspectRatio='none' "
                         "style='height: 80px' role='img' aria-label='%s'>",
                         static_cast<int>(CHART_WIDTH), static_cast<int>(CHART_HEIGHT),
                         _(L"Sentence lengths throughout the document"));
    for (size_t i = 0; i < barCount; ++i)
        {
        // each bar shows the longest sentence in its section of the document
        const auto bucketStart =
            std::next(content.m_sentenceLengths.cbegin(),
                      static_cast<std::ptrdiff_t>(safe_divide(i * sentenceCount, barCount)));
        const auto bucketEnd =
            std::next(content.m_sentenceLengths.cbegin(),
                      static_cast<std::ptrdiff_t>(safe_divide((i + 1) * sentenceCount, barCount)));
        const double length = *std::max_element(bucketStart, bucketEnd);
        const double barHeight = std::max(safe_divide(length, maxLength) * CHART_HEIGHT, 1.0);
        svg += wxString::Format(
            L"<rect class='dash-bar%s' x='%.2f' y='%.2f' width='%.2f' height='%.2f'/>",
            (content.m_difficultSentenceLength > 0 && length > content.m_difficultSentenceLength) ?
                L" dash-bad" :
                L"",
            static_cast<double>(i) * barWidth, CHART_HEIGHT - barHeight,
            std::max(barWidth - 1, 0.5), barHeight);
        }
    if (content.m_difficultSentenceLength > 0)
        {
        const double thresholdY =
            CHART_HEIGHT -
            (safe_divide(content.m_difficultSentenceLength, maxLength) * CHART_HEIGHT);
        svg += wxString::Format(L"<line class='dash-threshold' x1='0' y1='%.2f' x2='%d' y2='%.2f' "
                                "vector-effect='non-scaling-stroke'/>",
                                thresholdY, static_cast<int>(CHART_WIDTH), thresholdY);
        }
    svg += L"</svg>";

    return FormatLinkedCardStart(_(L"Sentence Lengths"), ToAnchor(NavLink::SentenceHeatmap)) + svg +
           L"<div class='dash-caption'>" +
           // longer documents are binned, with each bar showing its bin's longest sentence
           ((barCount < sentenceCount) ?
                wxString::Format(
                    // TRANSLATORS: %s is the number of words that makes a sentence difficult
                    _(L"From the start of the document to the end. Each bar is the longest "
                      "sentence in its part of the document. Red bars are parts with "
                      "a sentence of more than %s words."),
                    FormatNumber(content.m_difficultSentenceLength, 0)) :
                wxString::Format(
                    // TRANSLATORS: %s is the number of words that makes a sentence difficult
                    _(L"From the start of the document to the end. Red bars are "
                      "sentences of more than %s words."),
                    FormatNumber(content.m_difficultSentenceLength, 0))) +
           L"</div></div>";
    }

//------------------------------------------------
wxString DashboardFormat::FormatGraph(const DashboardGraph& graph)
    {
    if (graph.m_svg.empty() || graph.m_size.GetWidth() <= 0 || graph.m_size.GetHeight() <= 0)
        {
        return {};
        }
    return FormatLinkedCardStart(graph.m_label, graph.m_anchor) +
           wxString::Format(L"<svg class='dash-graph' xmlns='http://www.w3.org/2000/svg' "
                            "viewBox='0 0 %d %d' role='img' aria-label='%s'>%s</svg></div>",
                            graph.m_size.GetWidth(), graph.m_size.GetHeight(),
                            Encode(graph.m_label), graph.m_svg);
    }

//------------------------------------------------
double DashboardFormat::GetFeaturedScore(const DashboardTestResult& result) noexcept
    {
    return std::isfinite(result.m_gradeLevel) ? result.m_gradeLevel :
           std::isfinite(result.m_clozeScore) ? result.m_clozeScore :
                                                result.m_indexScore;
    }

//------------------------------------------------
wxString DashboardFormat::Encode(const wxString& text)
    {
    wxString encoded{ lily_of_the_valley::html_encode_text::simple_encode(text.wc_str()) };
    // also safe for single-quoted attributes
    encoded.Replace(L"'", L"&#39;");
    return encoded;
    }

//------------------------------------------------
wxString DashboardFormat::FormatNumber(const double value, const int precision)
    {
    return wxNumberFormatter::ToString(value, precision,
                                       wxNumberFormatter::Style::Style_WithThousandsSep |
                                           wxNumberFormatter::Style::Style_NoTrailingZeroes);
    }
