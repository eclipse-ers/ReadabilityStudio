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

/*== == == == == == == == == == == == == == == == == == == == == == == == == == == == == == == =*\
||                                                                                              ||
||                    +----------------------------------------------+                          ||
||                    | /   /   /   /   /   /      @@@@@@@@@@@@@@@@@@|                          ||
||                    |                       /      @@@@@@@@@@@@@@@@|                          ||
||                    |                  /        /    @@@@@@@@@@@@@@|                          ||
||                    |              /        /          @@@@@@@@@@@@|                          ||
||                    |          /         /        /      @@@@@@@@@@|                          ||
||                    |      /          /         /    /     @@@@@@@@|                          ||
||                    |              /          /     /     /  @@@@@@|                          ||
||                    |           /           /      /      /    @@@@|                          ||
||                    |@       /            /       /       /      @@|                          ||
||                    |@@@                /        /        /       @|                          ||
||                    |@@@@@@           /         /         /        |                          ||
||                    |@@@@@@@@@                 /          /        |                          ||
||                    |@@@@@@@@@@@              /           /        |                          ||
||                    |@@@@@@@@@@@@@@          /            /        |                          ||
||                    |@@@@@@@@@@@@@@@@@                    /        |                          ||
||                    |@@@@@@@@@@@@@@@@@@@@                 /        |                          ||
||                    |@@@@@@@@@@@@@@@@@@@@@@@                       |                          ||
||                    +----------------------------------------------+                          ||
||                                                                                              ||
||    RRRRR   EEEEE   AAAAA   DDDD    AAAAA   BBBBB   IIIII   L       IIIII   TTTTT    Y   Y    ||
||    R   R   E       A   A   D   D   A   A   B   B     I     L         I       T      Y   Y    ||
||    RRRR    EEEE    AAAAA   D   D   AAAAA   BBBB      I     L         I       T       Y Y     ||
||    R  R    E       A   A   D   D   A   A   B   B     I     L         I       T        Y      ||
||    R   R   EEEEE   A   A   DDDD    A   A   BBBBB   IIIII   LLLLL   IIIII     T        Y      ||
||                                                                                              ||
||                                            SSSS    TTTTT   U   U   DDDD    IIIII   OOOO      ||
||                                            S         T     U   U   D   D     I    O    O     ||
||                                            SSSS      T     U   U   D   D     I    O    O     ||
||                                               S      T     U   U   D   D     I    O    O     ||
||                                            SSSS      T     UUUUU   DDDD    IIIII   OOOO      ||
||                                                                                              ||
\*== == == == == == == == == == == == == == == == == == == == == == == == == == == == == == == =*/

#ifndef BASE_PROJECT_VIEW_H
#define BASE_PROJECT_VIEW_H

#include "../Wisteria-Dataviz/src/reporting/htmldashboardprintout.h"
#include "../Wisteria-Dataviz/src/ui/controls/listctrlex.h"
#include "../Wisteria-Dataviz/src/ui/controls/searchpanel.h"
#include "../Wisteria-Dataviz/src/ui/controls/sidebar.h"
#include "../Wisteria-Dataviz/src/ui/controls/tellmectrl.h"
#include "../Wisteria-Dataviz/src/util/formulaformat.h"
#include "../Wisteria-Dataviz/src/util/idhelpers.h"
#include "../Wisteria-Dataviz/src/util/parentblocker.h"
#include "../Wisteria-Dataviz/src/util/warningmanager.h"
#include "../readability/readability_test.h"
#include "../results-format/readability_messages.h"
#include "../ui/controls/explanation_listctrl.h"
#include "project_frame.h"
#include "project_navigation_links.h"
#include <cwctype>
#include <wx/filename.h>
#include <wx/infobar.h>

/// @brief Base view for batch and standard projects.
class BaseProjectView : public wxView
    {
  public:
    BaseProjectView() = default;
    BaseProjectView(const BaseProjectView&) = delete;
    BaseProjectView& operator=(const BaseProjectView&) = delete;

    ~BaseProjectView() override;

    /// @brief How an @c ID_EXPORT_ALL command exports, which is sent as the event's int.
    /// @details This lets callers that already know the method (e.g., the backstage)
    ///     skip asking the user for it.
    enum class ExportAllMethod
        {
        /// @brief Ask the user how to export.
        Ask,
        /// @brief Export everything into a single HTML report.
        SingleReport,
        /// @brief Export each result window into a separate file.
        SeparateFiles,
        /// @brief Export the dashboard, scores, and graphs into an interactive HTML dashboard.
        HtmlDashboard
        };

    void SetLeftPaneSize(const int leftPaneWidth)
        {
        m_splitter->SetMinimumPaneSize(leftPaneWidth);
        m_splitter->SplitVertically(m_splitter->GetWindow1(), m_splitter->GetWindow2(),
                                    leftPaneWidth);
        }

    void ShowSideBar(const bool show = true);

    [[nodiscard]]
    bool IsSideBarShown() const noexcept
        {
        return m_sidebarShown;
        }

    [[nodiscard]]
    wxMenuBar* GetMenuBar() noexcept
        {
        return m_menuBar;
        }

    [[nodiscard]]
    wxSplitterWindow* GetSplitter() noexcept
        {
        return m_splitter;
        }

    [[nodiscard]]
    wxBoxSizer* GetWorkSpaceSizer() noexcept
        {
        return m_workSpaceSizer;
        }

    [[nodiscard]]
    Wisteria::UI::SideBar* GetSideBar() noexcept
        {
        return m_sideBar;
        }

    [[nodiscard]]
    const Wisteria::UI::SideBar* GetSideBar() const noexcept
        {
        return m_sideBar;
        }

    [[nodiscard]]
    wxInfoBar* GetInfoBar() noexcept
        {
        return m_infoBar;
        }

    [[nodiscard]]
    const wxWindow* GetActiveProjectWindow() const noexcept
        {
        return m_activeWindow;
        }

    [[nodiscard]]
    wxWindow* GetActiveProjectWindow() noexcept
        {
        return m_activeWindow;
        }

    /// Fills the menus in the ribbon and checks/toggles all the options on the
    /// ribbon to match the project's settings.
    /// Also autofits the sidebar and makes the project the active document/window.
    void Present();

    // update toggle states of ribbon buttons after ribbon is created or
    // project was changed from properties dialog
    virtual void UpdateRibbonState() {}

    void ShowInfoMessage(const WarningMessage& message);

    bool OnCreate(wxDocument* doc, [[maybe_unused]] long flags) override;

    [[nodiscard]]
    static ProjectDocChildFrame* CreateChildFrame(wxDocument* doc, wxView* view);

    [[nodiscard]]
    ProjectDocChildFrame* GetDocFrame() noexcept
        {
        return m_frame;
        }

    [[nodiscard]]
    const ProjectDocChildFrame* GetDocFrame() const noexcept
        {
        return m_frame;
        }

    /// @returns The panel below the ribbon that hosts the workspace (and its info and search bars).
    [[nodiscard]]
    wxPanel* GetWorkSpacePanel() noexcept
        {
        return m_workSpacePanel;
        }

    [[nodiscard]]
    wxRibbonBar* GetRibbon() noexcept
        {
        return m_ribbon;
        }

    [[nodiscard]]
    wxAuiToolBar* GetQuickToolbar() noexcept
        {
        return m_quickToolbar;
        }

    [[nodiscard]]
    Wisteria::UI::SearchPanel* GetSearchPanel() noexcept
        {
        return m_searchCtrl;
        }

    // labels for the icons on the left-side pane used for project navigation
    [[nodiscard]]
    static wxString GetFormattedReportLabel()
        {
        return _(L"Formatted Report");
        }

    [[nodiscard]]
    static wxString GetTabularReportLabel()
        {
        return _(L"Tabular Report");
        }

    [[nodiscard]]
    static wxString GetWordsBreakdownLabel()
        {
        return _(L"Words Breakdown");
        }

    [[nodiscard]]
    static wxString GetSentencesBreakdownLabel()
        {
        return _(L"Sentences Breakdown");
        }

    [[nodiscard]]
    static wxString GetDifficultWordsLabel()
        {
        return _(L"Difficult Words");
        }

    [[nodiscard]]
    static wxString GetReadabilityScoresLabel()
        {
        return _(L"Readability Scores");
        }

    [[nodiscard]]
    static wxString GetHighlightedReportsLabel()
        {
        return _(L"Highlighted Reports");
        }

    [[nodiscard]]
    static wxString GetGraphsLabel()
        {
        return _(L"Graphs");
        }

    [[nodiscard]]
    static wxString GetGrammarLabel()
        {
        return _(L"Grammar");
        }

    [[nodiscard]]
    static wxString GetDashboardLabel()
        {
        return _(L"Dashboard");
        }

    [[nodiscard]]
    static wxString GetPlainLanguageGuideLabel()
        {
        return _(L"Plain Language Guide");
        }

    [[nodiscard]]
    static wxString GetNoneLabel()
        {
        return _(L"None");
        }

    /// @brief Determines whether a string is two-letters (ASCII).
    [[nodiscard]]
    static bool IsTwoLetters(const wxString& str)
        {
        return (str.length() == 2 && std::iswalpha(static_cast<wint_t>(str[0])) &&
                std::iswalpha(static_cast<wint_t>(str[1])));
        }

    /// @brief Converts a bundled Plain Language Guide list's filename to a display
    ///     label (e.g., "legal-terms.txt" -> "Legal terms"; "legal-terms-en.txt" ->
    ///     "Legal terms (EN)"; an empty filename -> "None").
    /// @param fileName The list's filename.
    /// @returns The display label.
    [[nodiscard]]
    static wxString PlainLanguageGuideListNameToLabel(const wxString& fileName)
        {
        if (fileName.empty())
            {
            return GetNoneLabel();
            }
        wxString stem{ wxFileName{ fileName }.GetName() };
        // trailing "-XX" language code suffix (e.g., "-en") is shown as "(XX)"
        wxString langCode;
        const auto lastDash = stem.find_last_of(L'-');
        if (lastDash != wxString::npos)
            {
            wxString candidate{ stem.substr(lastDash + 1) };
            if (IsTwoLetters(candidate))
                {
                langCode = std::move(candidate);
                stem = stem.substr(0, lastDash);
                }
            }
        stem.Replace(L"-", L" ");
        wxString label{ stem.Capitalize() };
        if (!langCode.empty())
            {
            label += L" (" + langCode.Upper() + L")";
            }
        return label;
        }

    /// @brief Converts a Plain Language Guide display label back to its bundled
    ///     list's filename (e.g., "Legal terms" -> "legal-terms.txt"; "Legal terms (EN)" ->
    ///     "legal-terms-en.txt"; "None" -> "").
    /// @param label The display label.
    /// @returns The list's filename.
    [[nodiscard]]
    static wxString PlainLanguageGuideLabelToListName(const wxString& label)
        {
        if (label.CmpNoCase(GetNoneLabel()) == 0 || label.empty())
            {
            return {};
            }
        wxString base{ label };
        wxString langCode;
        // trailing " (XX)" language code suffix
        const auto openParen = base.find_last_of(L'(');
        if (base.EndsWith(L")") && openParen != wxString::npos)
            {
            wxString candidate{ base.substr(openParen + 1, base.length() - openParen - 2) };
            if (IsTwoLetters(candidate))
                {
                langCode = std::move(candidate);
                base = base.substr(0, openParen);
                base.Trim();
                }
            }
        wxString fileName{ base.Lower() };
        fileName.Replace(L" ", L"-");
        if (!langCode.empty())
            {
            fileName += L"-" + langCode.Lower();
            }
        fileName += L".txt";
        return fileName;
        }

    [[nodiscard]]
    static wxString GetDolchLabel()
        {
        return _(L"Sight Words");
        }

    [[nodiscard]]
    static wxString GetBoxPlotsLabel()
        {
        return _(L"Box Plots");
        }

    [[nodiscard]]
    static wxString GetTestGraphsLabel()
        {
        return _(L"Readability Graphs");
        }

    [[nodiscard]]
    static wxString GetWarningLabel()
        {
        return _(L"Warnings");
        }

    // label functions
    [[nodiscard]]
    static wxString GetSentenceStartingWithConjunctionsLabel()
        {
        return _(L"Sentences that begin with conjunctions");
        }

    [[nodiscard]]
    static wxString GetSentenceStartingWithConjunctionsTabLabel()
        {
        return _(L"Conjunction-starting Sentences");
        }

    [[nodiscard]]
    static wxString GetSentenceStartingWithLowercaseLabel()
        {
        return _(L"Sentences that begin with lowercased words");
        }

    [[nodiscard]]
    static wxString GetSentenceStartingWithLowercaseTabLabel()
        {
        return _(L"Lowercased Sentences");
        }

    [[nodiscard]]
    static wxString GetWordyPhrasesTabLabel()
        {
        return _(L"Wordy Items");
        }

    [[nodiscard]]
    static wxString GetRedundantPhrasesTabLabel()
        {
        return _(L"Redundant Phrases");
        }

    [[nodiscard]]
    static wxString GetClichesTabLabel()
        {
        return _(L"Clichés");
        }

    [[nodiscard]]
    static wxString GetPhrasingErrorsTabLabel()
        {
        return _(L"Errors & Misspellings");
        }

    [[nodiscard]]
    static wxString GetSummaryStatisticsLabel()
        {
        return _(L"Summary Statistics");
        }

    [[nodiscard]]
    static wxString GetHistogramsLabel()
        {
        return _(L"Histograms");
        }

    [[nodiscard]]
    static wxString GetCoverageChartTabLabel()
        {
        return _(L"Coverage Chart");
        }

    [[nodiscard]]
    static wxString GetWordCountsLabel()
        {
        return _(L"Word Counts");
        }

    [[nodiscard]]
    static wxString GetSyllableCountsLabel()
        {
        return _(L"Syllable Counts");
        }

    [[nodiscard]]
    static wxString GetSentenceLengthBoxPlotLabel()
        {
        return _(L"Lengths (Spread)");
        }

    [[nodiscard]]
    static wxString GetSentenceLengthHistogramLabel()
        {
        return _(L"Lengths (Distribution)");
        }

    [[nodiscard]]
    static wxString GetSentenceLengthHeatmapLabel()
        {
        return _(L"Lengths (Density)");
        }

    [[nodiscard]]
    static wxString GetWordCloudLabel()
        {
        return _(L"Key Word Cloud");
        }

    // Dolch labels
    [[nodiscard]]
    static wxString GetDolchWordTabLabel()
        {
        return _(L"Dolch Words");
        }

    [[nodiscard]]
    static wxString GetNonDolchWordTabLabel()
        {
        return _(L"Non-Dolch Words");
        }

    [[nodiscard]]
    static wxString GetUnusedDolchWordTabLabel()
        {
        return _(L"Unused Dolch Words");
        }

    [[nodiscard]]
    static wxString GetDolchCoverageTabLabel()
        {
        return _(L"Dolch Word Coverage");
        }

    // batch tab labels
    [[nodiscard]]
    static wxString GetRawScoresTabLabel()
        {
        return _(L"Raw Scores");
        }

    // stat headers
    [[nodiscard]]
    static wxString GetAverageLabel()
        {
        return _(L"Average (Mean)");
        }

    [[nodiscard]]
    static wxString GetMedianLabel()
        {
        return _(L"Median");
        }

    [[nodiscard]]
    static wxString GetModeLabel()
        {
        // TRANSLATORS: Statistical modes. (Most frequently occurring values in a data range.)
        return _(L"Modes");
        }

    [[nodiscard]]
    static wxString GetStdDevLabel()
        {
        return _(L"Std. Dev.");
        }

    // errors
    [[nodiscard]]
    static wxString GetFailedLabel()
        {
        // TRANSLATORS: This is an adjective
        return L"⚠ " + _(L"Failed");
        } // includes warning emoji

    // tab labels
    [[nodiscard]]
    static wxString GetAllWordsLabel()
        {
        return _(L"All Words");
        }

    [[nodiscard]]
    static wxString GetKeyWordsLabel()
        {
        // TRANSLATORS: "Key" as in important.
        return _(L"Key Words");
        }

    [[nodiscard]]
    static wxString GetRepeatedWordsLabel()
        {
        return _(L"Repeated Words");
        }

    [[nodiscard]]
    static wxString GetLongSentencesLabel()
        {
        return _(L"Long Sentences");
        }

    [[nodiscard]]
    static wxString GetRaygorLabel()
        {
        return _(L"Raygor Estimate");
        }

    [[nodiscard]]
    static wxString GetFryLabel()
        {
        return _(L"Fry Graph");
        }

    [[nodiscard]]
    static wxString GetGilliamPenaMountainFryLabel()
        {
        return _(L"Gilliam-Peña-Mountain Graph");
        }

    [[nodiscard]]
    static wxString GetFraseLabel()
        {
        return _(L"FRASE Graph");
        }

    [[nodiscard]]
    static wxString GetSchwartzLabel()
        {
        return _(L"Schwartz Graph");
        }

    [[nodiscard]]
    static wxString GetLixGaugeLabel()
        {
        return _(L"Lix Gauge");
        }

    [[nodiscard]]
    static wxString GetGermanLixGaugeLabel()
        {
        return _(L"German Lix Gauge");
        }

    [[nodiscard]]
    static wxString GetFleschChartLabel()
        {
        return _(L"Flesch Chart");
        }

    [[nodiscard]]
    static wxString GetInfleszScaleLabel()
        {
        return _(L"INFLESZ Scale");
        }

    [[nodiscard]]
    static wxString GetDB2Label()
        {
        return _DT(L"Danielson-Bryan 2");
        }

    [[nodiscard]]
    static wxString GetCrawfordGraphLabel()
        {
        return _(L"Crawford Graph");
        }

    /// @returns The default order of tests to feature as the top score on the
    ///     dashboard (for a given language).
    /// @param language The project's language.
    [[nodiscard]]
    static std::vector<std::wstring>
    GetDefaultDashboardTestRanking(const readability::test_language language)
        {
        switch (language)
            {
        case readability::test_language::spanish_test:
            return { ReadabilityMessages::SOL_SPANISH().ToStdWstring(),
                     ReadabilityMessages::FRASE().ToStdWstring(),
                     ReadabilityMessages::GPM_FRY().ToStdWstring(),
                     ReadabilityMessages::CRAWFORD().ToStdWstring(),
                     ReadabilityMessages::INFLESZ().ToStdWstring(),
                     ReadabilityMessages::LIX().ToStdWstring() };
        case readability::test_language::german_test:
            return { ReadabilityMessages::NEUE_WIENER_SACHTEXTFORMEL1().ToStdWstring(),
                     ReadabilityMessages::AMSTAD().ToStdWstring(),
                     ReadabilityMessages::SCHWARTZ().ToStdWstring(),
                     ReadabilityMessages::WHEELER_SMITH_BAMBERGER_VANECEK().ToStdWstring(),
                     ReadabilityMessages::QU().ToStdWstring(),
                     ReadabilityMessages::LIX().ToStdWstring() };
        default:
            return { ReadabilityMessages::FLESCH_KINCAID().ToStdWstring(),
                     ReadabilityMessages::FLESCH().ToStdWstring(),
                     ReadabilityMessages::GUNNING_FOG().ToStdWstring(),
                     ReadabilityMessages::SMOG().ToStdWstring(),
                     ReadabilityMessages::FRY().ToStdWstring(),
                     ReadabilityMessages::RAYGOR().ToStdWstring(),
                     ReadabilityMessages::LIX().ToStdWstring() };
            }
        }

    /// @returns The readability graphs that can be featured on the dashboard
    ///     for a given language, in their default order. Each is a pair of the graph's
    ///     ID (its @c NavLink anchor) and its display label.
    /// @param language The project's language.
    [[nodiscard]]
    static std::vector<std::pair<std::wstring, wxString>>
    GetDashboardReadabilityGraphChoices(const readability::test_language language)
        {
        switch (language)
            {
        case readability::test_language::spanish_test:
            return { { std::wstring{ NavLink::FraseGraph }, GetFraseLabel() },
                     { std::wstring{ NavLink::Inflesz }, GetInfleszScaleLabel() },
                     { std::wstring{ NavLink::GilliamPenaMountainGraph },
                       GetGilliamPenaMountainFryLabel() },
                     { std::wstring{ NavLink::CrawfordGraph }, GetCrawfordGraphLabel() },
                     { std::wstring{ NavLink::LixGauge }, GetLixGaugeLabel() } };
        case readability::test_language::german_test:
            return { { std::wstring{ NavLink::Schwartz }, GetSchwartzLabel() },
                     { std::wstring{ NavLink::GermanLixGauge }, GetGermanLixGaugeLabel() },
                     { std::wstring{ NavLink::LixGauge }, GetLixGaugeLabel() } };
        default:
            return { { std::wstring{ NavLink::FryGraph }, GetFryLabel() },
                     { std::wstring{ NavLink::RaygorGraph }, GetRaygorLabel() },
                     { std::wstring{ NavLink::FleschChart }, GetFleschChartLabel() },
                     { std::wstring{ NavLink::LixGauge }, GetLixGaugeLabel() },
                     { std::wstring{ NavLink::DanielsonBryan2 }, GetDB2Label() } };
            }
        }

    /// @returns The default order of readability graphs to feature on the
    ///     dashboard for a given language (as @c NavLink anchors).
    /// @param language The project's language.
    [[nodiscard]]
    static std::vector<std::wstring>
    GetDefaultDashboardReadabilityGraphRanking(const readability::test_language language)
        {
        std::vector<std::wstring> ranking;
        for (const auto& graphChoice : GetDashboardReadabilityGraphChoices(language))
            {
            ranking.push_back(graphChoice.first);
            }
        return ranking;
        }

    /// @returns The statistical graphs that can be featured on the dashboard,
    ///     in their default order. Each is a pair of the graph's ID (its @c NavLink anchor)
    ///     and its display label.
    [[nodiscard]]
    static std::vector<std::pair<std::wstring, wxString>> GetDashboardStatisticalGraphChoices()
        {
        return { { std::wstring{ NavLink::SyllablePieChart }, _(L"Syllable Counts (Pie Chart)") },
                 { std::wstring{ NavLink::SyllableHistogram }, _(L"Syllable Counts (Histogram)") },
                 { std::wstring{ NavLink::WordCounts }, GetWordCountsLabel() },
                 { std::wstring{ NavLink::SentenceBoxPlot }, _(L"Sentence Lengths (Spread)") },
                 { std::wstring{ NavLink::SentenceHistogram },
                   _(L"Sentence Lengths (Distribution)") },
                 { std::wstring{ NavLink::SentenceHeatmap }, _(L"Sentence Lengths (Density)") },
                 { std::wstring{ NavLink::WordCloud }, GetWordCloudLabel() } };
        }

    /// @returns The default order of statistical graphs to feature on the
    ///     dashboard (as @c NavLink anchors).
    [[nodiscard]]
    static std::vector<std::wstring> GetDefaultDashboardStatisticalGraphRanking()
        {
        std::vector<std::wstring> ranking;
        for (const auto& graphChoice : GetDashboardStatisticalGraphChoices())
            {
            ranking.push_back(graphChoice.first);
            }
        return ranking;
        }

    [[nodiscard]]
    static wxString GetSixCharWordsLabel()
        {
        return _(L"6+ Characters");
        }

    [[nodiscard]]
    static wxString GetSixCharWordsListLabel()
        {
        return _(L"6+ Characters List");
        }

    [[nodiscard]]
    static wxString GetSixCharWordsReportLabel()
        {
        return _(L"6+ Characters Report");
        }

    [[nodiscard]]
    static wxString GetThreeSyllableWordsLabel()
        {
        return _(L"3+ Syllables");
        }

    [[nodiscard]]
    static wxString GetThreeSyllableListWordsLabel()
        {
        return _(L"3+ Syllables List");
        }

    [[nodiscard]]
    static wxString GetThreeSyllableReportWordsLabel()
        {
        return _(L"3+ Syllables Report");
        }

    [[nodiscard]]
    static wxString GetProperNounsLabel()
        {
        return _(L"Proper Nouns");
        }

    [[nodiscard]]
    static wxString GetContractionsLabel()
        {
        return _(L"Contractions");
        }

    [[nodiscard]]
    static wxString GetOverusedWordsBySentenceLabel()
        {
        return _(L"Overused Words (x Sentence)");
        }

    [[nodiscard]]
    static wxString GetMisspellingsLabel()
        {
        return _(L"Possible Misspellings");
        }

    [[nodiscard]]
    static wxString GetArticleMismatchesLabel()
        {
        return _(L"Article Mismatches");
        }

    [[nodiscard]]
    static wxString GetPassiveLabel()
        {
        return _(L"Passive Voice");
        }

    [[nodiscard]]
    static wxString GetDaleChallLabel()
        {
        return _DT(L"Dale-Chall");
        }

    [[nodiscard]]
    static wxString GetSpacheLabel()
        {
        return _DT(L"Spache");
        }

    [[nodiscard]]
    static wxString GetHarrisJacobsonLabel()
        {
        return _DT(L"Harris-Jacobson");
        }

    // icon emojis used for goals, reports, and test results
    [[nodiscard]]
    static wxString GetCheckmarkEmoji()
        {
        return L"✔";
        }

    [[nodiscard]]
    static wxString GetWarningEmoji()
        {
        return L"⚠";
        }

    [[nodiscard]]
    static wxString GetNoteEmoji()
        {
        return L"📝";
        }

    [[nodiscard]]
    long GetMaxColumnWidth() const noexcept
        {
        return m_maxColumnWidth;
        }

    // list IDs
    //----------
    constexpr static int SENTENCES_CONJUNCTION_START_LIST_PAGE_ID = wxID_HIGHEST;
    constexpr static int SENTENCES_LOWERCASE_START_LIST_PAGE_ID = wxID_HIGHEST + 1;
    constexpr static int WORDY_PHRASES_LIST_PAGE_ID = wxID_HIGHEST + 2;
    constexpr static int REDUNDANT_PHRASE_LIST_PAGE_ID = wxID_HIGHEST + 3;
    constexpr static int CLICHES_LIST_PAGE_ID = wxID_HIGHEST + 4;
    constexpr static int DUPLICATES_LIST_PAGE_ID = wxID_HIGHEST + 5;
    constexpr static int INCORRECT_ARTICLE_PAGE_ID = wxID_HIGHEST + 6;
    constexpr static int PASSIVE_VOICE_PAGE_ID = wxID_HIGHEST + 7;
    constexpr static int LONG_SENTENCES_LIST_PAGE_ID = wxID_HIGHEST + 8;
    constexpr static int HARD_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 9;
    constexpr static int LONG_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 10;
    constexpr static int DC_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 11;
    constexpr static int SPACHE_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 12;
    constexpr static int ALL_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 13;
    constexpr static int ALL_WORDS_CONDENSED_LIST_PAGE_ID = wxID_HIGHEST + 14;
    constexpr static int PROPER_NOUNS_LIST_PAGE_ID = wxID_HIGHEST + 15;
    constexpr static int CONTRACTIONS_LIST_PAGE_ID = wxID_HIGHEST + 16;
    constexpr static int OVERUSED_WORDS_BY_SENTENCE_LIST_PAGE_ID = wxID_HIGHEST + 17;
    constexpr static int HARRIS_JACOBSON_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 18;
    constexpr static int MISSPELLED_WORD_LIST_PAGE_ID = wxID_HIGHEST + 19;
    constexpr static int WORDING_ERRORS_LIST_PAGE_ID = wxID_HIGHEST + 20;
    constexpr static int PLAIN_LANGUAGE_GUIDE_PAGE_ID = wxID_HIGHEST + 21;
    // only window in the Dashboard section,
    // so we will reuse this ID for the sidebar section also (below)
    constexpr static int DASHBOARD_PAGE_ID = wxID_HIGHEST + 22;
    // graph IDs
    //----------
    constexpr static int WORD_BREAKDOWN_PAGE_ID = wxID_HIGHEST + 30;
    constexpr static int FRY_PAGE_ID = wxID_HIGHEST + 31;
    constexpr static int RAYGOR_PAGE_ID = wxID_HIGHEST + 32;
    constexpr static int FRASE_PAGE_ID = wxID_HIGHEST + 33;
    constexpr static int SCHWARTZ_PAGE_ID = wxID_HIGHEST + 34;
    constexpr static int LIX_GAUGE_PAGE_ID = wxID_HIGHEST + 35;
    constexpr static int LIX_GAUGE_GERMAN_PAGE_ID = wxID_HIGHEST + 36;
    constexpr static int DB2_PAGE_ID = wxID_HIGHEST + 37;
    constexpr static int FLESCH_CHART_PAGE_ID = wxID_HIGHEST + 38;
    constexpr static int CRAWFORD_GRAPH_PAGE_ID = wxID_HIGHEST + 39;
    constexpr static int DOLCH_COVERAGE_CHART_PAGE_ID = wxID_HIGHEST + 40;
    constexpr static int DOLCH_BREAKDOWN_PAGE_ID = wxID_HIGHEST + 41;
    constexpr static int GPM_FRY_PAGE_ID = wxID_HIGHEST + 42;
    constexpr static int SENTENCE_BOX_PLOT_PAGE_ID = wxID_HIGHEST + 43;
    constexpr static int SENTENCE_HISTOGRAM_PAGE_ID = wxID_HIGHEST + 44;
    constexpr static int SYLLABLE_HISTOGRAM_PAGE_ID = wxID_HIGHEST + 45;
    constexpr static int SYLLABLE_PIECHART_PAGE_ID = wxID_HIGHEST + 46;
    constexpr static int SENTENCE_HEATMAP_PAGE_ID = wxID_HIGHEST + 47;
    constexpr static int WORD_CLOUD_PAGE_ID = wxID_HIGHEST + 48;
    constexpr static int INFLESZ_GRAPH_PAGE_ID = wxID_HIGHEST + 49;
    // batch IDs
    //----------
    constexpr static int ID_SCORE_LIST_PAGE_ID = wxID_HIGHEST + 60;
    constexpr static int ID_DIFFICULT_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 61;
    constexpr static int ID_DOLCH_COVERAGE_LIST_PAGE_ID = wxID_HIGHEST + 62;
    constexpr static int ID_DOLCH_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 63;
    constexpr static int ID_NON_DOLCH_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 64;
    // only window in the warnings section,
    // so we will reuse this ID for the sidebar section also (below)
    constexpr static int ID_WARNING_LIST_PAGE_ID = wxID_HIGHEST + 65;
    constexpr static int ID_SCORE_STATS_LIST_PAGE_ID = wxID_HIGHEST + 66;
    constexpr static int ID_AGGREGATED_DOC_SCORES_LIST_PAGE_ID = wxID_HIGHEST + 67;
    constexpr static int ID_AGGREGATED_CLOZE_SCORES_LIST_PAGE_ID = wxID_HIGHEST + 68;
    // Dolch IDs
    //----------
    constexpr static int DOLCH_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 70;
    constexpr static int NON_DOLCH_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 71;
    constexpr static int UNUSED_DOLCH_WORDS_LIST_PAGE_ID = wxID_HIGHEST + 72;
    constexpr static int DOLCH_WORDS_TEXT_PAGE_ID = wxID_HIGHEST + 73;
    constexpr static int NON_DOLCH_WORDS_TEXT_PAGE_ID = wxID_HIGHEST + 74;
    constexpr static int DOLCH_STATS_PAGE_ID = wxID_HIGHEST + 75;
    // stats/scores IDs
    //----------
    constexpr static int STATS_REPORT_PAGE_ID = wxID_HIGHEST + 80;
    constexpr static int STATS_LIST_PAGE_ID = wxID_HIGHEST + 81;
    constexpr static int READABILITY_SCORES_PAGE_ID = wxID_HIGHEST + 82;
    constexpr static int READABILITY_SCORES_SUMMARY_REPORT_PAGE_ID = wxID_HIGHEST + 83;
    constexpr static int READABILITY_GOALS_PAGE_ID = wxID_HIGHEST + 84;
    // highlighted words IDs
    //----------
    constexpr static int LONG_WORDS_TEXT_PAGE_ID = wxID_HIGHEST + 85;
    constexpr static int DC_WORDS_TEXT_PAGE_ID = wxID_HIGHEST + 86;
    constexpr static int SPACHE_WORDS_TEXT_PAGE_ID = wxID_HIGHEST + 87;
    constexpr static int HARRIS_JACOBSON_WORDS_TEXT_PAGE_ID = wxID_HIGHEST + 88;
    constexpr static int HARD_WORDS_TEXT_PAGE_ID = wxID_HIGHEST + 89;
    constexpr static int LONG_SENTENCES_AND_WORDINESS_TEXT_PAGE_ID = wxID_HIGHEST + 90;
    // sidebar IDs (main categories)
    //----------
    constexpr static int SIDEBAR_WORDS_BREAKDOWN_SECTION_ID = wxID_HIGHEST + 91;
    constexpr static int SIDEBAR_READABILITY_SCORES_SECTION_ID = wxID_HIGHEST + 92;
    constexpr static int SIDEBAR_GRAMMAR_SECTION_ID = wxID_HIGHEST + 93;
    constexpr static int SIDEBAR_DOLCH_SECTION_ID = wxID_HIGHEST + 94;
    constexpr static int SIDEBAR_WARNINGS_SECTION_ID = ID_WARNING_LIST_PAGE_ID;
    constexpr static int SIDEBAR_BOXPLOTS_SECTION_ID = wxID_HIGHEST + 95;
    constexpr static int SIDEBAR_HISTOGRAMS_SECTION_ID = wxID_HIGHEST + 96;
    constexpr static int SIDEBAR_STATS_SUMMARY_SECTION_ID = wxID_HIGHEST + 97;
    constexpr static int SIDEBAR_SENTENCES_BREAKDOWN_SECTION_ID = wxID_HIGHEST + 98;
    constexpr static int SIDEBAR_PLAIN_LANGUAGE_GUIDE_SECTION_ID = PLAIN_LANGUAGE_GUIDE_PAGE_ID;
    constexpr static int SIDEBAR_DASHBOARD_SECTION_ID = DASHBOARD_PAGE_ID;
    // ribbon
    //----------
    constexpr static int RIBBON_TOOLS_BUTTON_BAR_ID = wxID_HIGHEST + 99;
    // Sidebar IDs for custom test windows.
    // Don't add any IDs between here and 1,000 above it; we will lock this whole range for that.
    constexpr static int SIDEBAR_CUSTOM_TESTS_START_ID = wxID_HIGHEST + 100;

    static IdRange& GetCustomTestSidebarIdRange() noexcept { return m_customTestSidebarIdRange; }

    /** @brief Saves the project's results (e.g., the dashboard and graphs)
            to an interactive HTML dashboard.
        @param filePath The path to save the dashboard to.
        @param options The export options. Its file path and CSS are set here,
            the CSS from the dashboard stylesheet and the theme named in @c options.
        @returns @c true if the dashboard was saved.*/
    bool ExportAllToHtmlDashboard(const wxString& filePath, Wisteria::HtmlDashboardOptions options);

  protected:
    /// @brief Asks for the HTML dashboard's options and file path, then exports it.
    void ExportAllToHtmlDashboardInteractive();

    /// @returns The pages of the HTML dashboard (e.g., the dashboard and graphs).
    ///     Each project type decides which of its windows to include.
    [[nodiscard]]
    virtual std::vector<Wisteria::ReportExportPage> GetHtmlDashboardPages()
        {
        return {};
        }

    /// @returns The folder of the HTML dashboard's stylesheet and themes,
    ///     or empty if it can't be found.
    [[nodiscard]]
    static wxString GetHtmlDashboardFolder();

    /// @returns The HTML dashboard export options, kept between exports
    ///     (and shared by both project types).
    [[nodiscard]]
    static Wisteria::HtmlDashboardOptions& GetHtmlDashboardOptions();

    wxWindow* m_activeWindow{ nullptr };
    static IdRange m_customTestSidebarIdRange;
    Wisteria::UI::SearchPanel* m_searchCtrl{ nullptr };
    wxInfoBar* m_infoBar{ nullptr };
    wxMenuBar* m_menuBar{ nullptr };

    constexpr static int LEFT_PANE = wxID_HIGHEST + 78;
    constexpr static int SPLITTER_ID = wxID_HIGHEST + 79;

  private:
    void OnActivateView(bool activate, wxView* oldView, wxView* newView) override;

    bool OnClose(bool deleteWindow) override;

    void OnDraw([[maybe_unused]] wxDC* dc) override {}

    void OnDClickRibbonBar([[maybe_unused]] wxRibbonBarEvent& event);

    void OnClickRibbonBar(wxRibbonBarEvent& event);

    void OnCloseInfoBar([[maybe_unused]] wxCommandEvent& event);

    /// @brief Undoes the focused text control's last edit, or else the last project change.
    void OnUndo(wxCommandEvent& event);
    /// @brief Redoes the focused text control's last edit, or else the last undone project change.
    void OnRedo(wxCommandEvent& event);
    /// @returns The focused text control, or null if there isn't one or it is read only.
    [[nodiscard]]
    static wxTextEntry* GetFocusedEditableTextEntry();

    /// @return the messages that won't be shown until client asks from them to be shown.
    [[nodiscard]]
    const std::set<WarningMessage>& GetQueuedMessages() const noexcept
        {
        return m_queuedMessages;
        }

    /// @brief Saves a message to be shown later, when ShowQueuedMessages() is called.
    /// @param message The message to queue.
    void AddQueuedMessage(const WarningMessage& message) { m_queuedMessages.insert(message); }

    ProjectDocChildFrame* m_frame{ nullptr };
    wxPanel* m_panel{ nullptr };
    // everything below the ribbon, which the backstage replaces while it is shown
    wxPanel* m_workSpacePanel{ nullptr };
    wxRibbonBar* m_ribbon{ nullptr };
    Wisteria::UI::SideBar* m_sideBar{ nullptr };
    wxAuiToolBar* m_quickToolbar{ nullptr };
    Wisteria::UI::TellMeCtrl* m_tellMeCtrl{ nullptr };
    wxSplitterWindow* m_splitter{ nullptr };
    wxBoxSizer* m_workSpaceSizer{ nullptr };
    // status flags
    bool m_presentedSuccessfully{ false };
    bool m_sidebarShown{ true };

    long m_maxColumnWidth{ 200 };

    // logged messages
    std::set<WarningMessage> m_queuedMessages;

    wxString m_lastShownMessageId;

    wxDECLARE_DYNAMIC_CLASS(BaseProjectView);
    };

#endif // BASE_PROJECT_VIEW_H
