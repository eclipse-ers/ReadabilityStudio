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

#ifndef RS_MAIN_APP_H
#define RS_MAIN_APP_H

#include "../Wisteria-Dataviz/src/math/mathematics.h"
#include "../Wisteria-Dataviz/src/ui/app.h"
#include "../Wisteria-Dataviz/src/ui/controls/codeeditor.h"
#include "../Wisteria-Dataviz/src/ui/controls/listctrlex.h"
#include "../Wisteria-Dataviz/src/ui/dialogs/aboutdlg.h"
#include "../Wisteria-Dataviz/src/ui/dialogs/functionbrowserdlg.h"
#include "../Wisteria-Dataviz/src/ui/dialogs/printerheaderfooterdlg.h"
#include "../Wisteria-Dataviz/src/ui/mainframe.h"
#include "../Wisteria-Dataviz/src/util/donttranslate.h"
#include "../Wisteria-Dataviz/src/util/formulaformat.h"
#include "../Wisteria-Dataviz/src/util/idhelpers.h"
#include "../Wisteria-Dataviz/src/util/logfile.h"
#include "../Wisteria-Dataviz/src/util/screenshot.h"
#include "../Wisteria-Dataviz/src/util/xml_format.h"
#include "../Wisteria-Dataviz/src/wxStartPage/startpage.h"
#include "../app/readability_app_options.h"
#include "../indexing/plain_language_phrase.h"
#include "../lua-scripting/readability_lua_interpreter.h"
#include "../readability/custom_readability_test.h"
#include "../readability/readability_project_test.h"
#include "../test-helpers/tests_functional.h"
#include "../ui/dialogs/web_harvester_dlg.h"
#include "../ui/dialogs/word_list_dlg.h"
#include "../webharvester/webharvester.h"
#include "version.h"
#include <algorithm>
#include <map>
#include <wx/evtloop.h>
#include <wx/file.h>
#include <wx/imaglist.h>
#include <wx/ribbon/art.h>
#include <wx/ribbon/backstage.h>
#include <wx/ribbon/backstagecontrols.h>
#include <wx/ribbon/bar.h>
#include <wx/ribbon/buttonbar.h>
#include <wx/ribbon/gallery.h>
#include <wx/ribbon/toolbar.h>
#include <wx/splitter.h>
#include <wx/srchctrl.h>
#include <wx/textdlg.h>
#include <wx/wx.h>

class BaseProject;

namespace Wisteria::UI
    {
    class ScriptWorkbenchPanel;
    }

using Wisteria::UI::LuaInterpreter;
using Wisteria::UI::ScriptWorkbenchPanel;

/// @brief Extended icon provider, which is connected to application's
///     custom icons.
class RSArtProvider final : public wxArtProvider
    {
  public:
    RSArtProvider();

  protected:
    [[nodiscard]]
    wxBitmapBundle CreateBitmapBundle(const wxArtID& id, const wxArtClient& client,
                                      const wxSize& size) final;

  private:
    std::map<wxArtID, wxString> m_idFileMap;
    };

class MainFrame final : public Wisteria::UI::BaseMainFrame
    {
  public:
    friend class ReadabilityApp;

    MainFrame(wxDocManager* manager, wxFrame* frame, const wxArrayString& defaultFileExtensions,
              const wxString& title, const wxPoint& pos, const wxSize& size, long type);
    MainFrame(const MainFrame&) = delete;
    MainFrame& operator=(const MainFrame&) = delete;

    ~MainFrame() override { wxLogDebug(__func__); }

    void OnAbout([[maybe_unused]] wxCommandEvent& event);
    void OnStartPageClick(const wxCommandEvent& event);
    void OnFileOpen(wxCommandEvent& event);
    void OnOpenDocument([[maybe_unused]] wxCommandEvent& event);
    void OnPaste([[maybe_unused]] wxCommandEvent& event);
    void OnPrinterHeaderFooter([[maybe_unused]] wxCommandEvent& event);
    void OnPrintWatermark([[maybe_unused]] wxCommandEvent& event);
    void OnBlankGraph(const wxCommandEvent& event);
    void OnTestsOverview([[maybe_unused]] wxRibbonButtonBarEvent& event);
    void OnClose(wxCloseEvent& event);
    /// @brief Checks for running scripts, processing projects, and unsaved scripts.
    /// @returns @c true if the application is safe to close.
    [[nodiscard]]
    bool ConfirmCanClose();
    void OnToolsOptions([[maybe_unused]] wxRibbonButtonBarEvent& event);
    void OnEditWordList([[maybe_unused]] wxCommandEvent& event);
    void OnEditPhraseList([[maybe_unused]] wxCommandEvent& event);
    void OnToolsWebHarvest([[maybe_unused]] wxRibbonButtonBarEvent& event);
    void OnToolsChapterSplit([[maybe_unused]] wxRibbonButtonBarEvent& event);
    void OnFindDuplicateFiles([[maybe_unused]] wxRibbonButtonBarEvent& event);
    void OnToolsMergeImages([[maybe_unused]] wxRibbonButtonBarEvent& event);
    void OnToolsImageEffect([[maybe_unused]] wxRibbonButtonBarEvent& event);
    void OnHelpContents([[maybe_unused]] wxCommandEvent& event) final;
    void OnHelpManual([[maybe_unused]] wxRibbonButtonBarEvent& event);
#ifndef APP_STORE_BUILD
    void OnHelpCheckForUpdates([[maybe_unused]] wxRibbonButtonBarEvent& event);
#endif
    void OnHelpSupport([[maybe_unused]] wxRibbonButtonBarEvent& event);
    void OnOpenExample(const wxCommandEvent& event);
    // pane events
    void OnWordListByPage(const wxCommandEvent& event);
    // custom test events
    void OnAddCustomTest(const wxCommandEvent& event);
    void OnEditCustomTest([[maybe_unused]] wxCommandEvent& event);
    void OnRemoveCustomTest([[maybe_unused]] wxCommandEvent& event);
    // custom test bundles
    void OnAddCustomTestBundle([[maybe_unused]] wxCommandEvent& event);
    void OnEditCustomTestBundle([[maybe_unused]] wxCommandEvent& event);
    void OnRemoveCustomTestBundle([[maybe_unused]] wxCommandEvent& event);
    // ribbon events
    void OnWordList(wxRibbonButtonBarEvent& event);
    void OnWordListDropdown(wxRibbonButtonBarEvent& event);
    void OnBlankGraphDropdown(wxRibbonButtonBarEvent& event);
    void OnNewDropdown(wxRibbonButtonBarEvent& event);
    void OnOpenDropdown(wxRibbonButtonBarEvent& event);
    void OnPrintDropdown(wxRibbonButtonBarEvent& event);
    void OnCustomTestsDropdown(wxRibbonButtonBarEvent& event);
    void OnTestBundlesDropdown(wxRibbonButtonBarEvent& event);
    void OnExampleDropdown(wxRibbonButtonBarEvent& event);
    void OnDictionaryDropdown(wxRibbonButtonBarEvent& event);
    void OnRibbonBarHelpClicked([[maybe_unused]] wxRibbonBarEvent& event);

    void OnEditEnglishDictionary([[maybe_unused]] wxCommandEvent& event);
    void OnEditDictionarySettings([[maybe_unused]] wxCommandEvent& event);

    /// @todo move to app class and accept reference types
    static void FillMenuWithTestBundles(wxMenu* testBundleMenu, const BaseProject* project,
                                        const bool includeDocMenuItems);
    static void FillMenuWithCustomTests(wxMenu* customTestMenu, const BaseProject* project,
                                        const bool includeDocMenuItems);
    void AddExamplesToMenu(wxMenu* exampleMenu);
    static void FillReadabilityMenu(wxMenu* primaryMenu, wxMenu* secondaryMenu, wxMenu* adultMenu,
                                    wxMenu* secondLanguageMenu, const BaseProject* project);

    /// @brief (Re)builds a menu with the bundled Plain Language Guide phrase lists
    ///     (plus a "None" entry), checking whichever entry matches @c currentListName.
    /// @param menu The menu to fill.
    /// @param currentListName The project's currently selected list.
    static void FillPlainLanguageGuideListMenu(wxMenu& menu, const wxString& currentListName);

    [[nodiscard]]
    static const std::map<int, wxString>& GetPlainLanguageGuideListMenuIds() noexcept
        {
        return m_plainLanguageGuideListMenuIds;
        }

    /// @brief (Re)builds a menu with the available report themes, checking
    ///     whichever entry matches @c currentThemeName.
    /// @param menu The menu to fill.
    /// @param currentThemeName The currently active report theme (a bundled CSS filename).
    static void FillReportThemeMenu(wxMenu& menu, const wxString& currentThemeName);

    [[nodiscard]]
    static const std::map<int, wxString>& GetReportThemeMenuIds() noexcept
        {
        return m_reportThemeMenuIds;
        }

    [[nodiscard]]
    static const std::map<int, wxString>& GetTestBundleMenuIds() noexcept
        {
        return m_testBundleMenuIds;
        }

    [[nodiscard]]
    static const std::map<int, wxString>& GetCustomTestMenuIds() noexcept
        {
        return m_customTestMenuIds;
        }

    [[nodiscard]]
    static const std::map<int, wxString>& GetExamplesMenuIds() noexcept
        {
        return m_examplesMenuIds;
        }

    void AddTestBundleToMenus(const wxString& bundleName);
    void RemoveTestBundleFromMenus(const wxString& bundleName);
    /// This also adds the new test to the menu of each open document/view,
    /// as well as the mainframe.
    void AddCustomTestToMenus(const wxString& testName);
    void RemoveCustomTestFromMenus(const wxString& testName);

    void Paste();

    [[nodiscard]]
    std::vector<wxBitmapBundle>& GetProjectSideBarImageList() noexcept
        {
        return m_projectSideBarImageList;
        }

    [[nodiscard]]
    wxStartPage* GetStartPage() const noexcept
        {
        return m_startPage;
        }

    // Note that some of these ribbon button bar IDs are used by
    // ribbons other than the project one. This is the communal collection
    // of all bar IDs for the program's ribbons.
    constexpr static wxWindowID ID_EDIT_RIBBON_BUTTON_BAR = wxID_HIGHEST;
    constexpr static wxWindowID ID_PROOFING_RIBBON_BUTTON_BAR = wxID_HIGHEST + 1;
    constexpr static wxWindowID ID_PARAGRAPH_DEDUCTION_RIBBON_BUTTON_BAR = wxID_HIGHEST + 2;
    constexpr static wxWindowID ID_TEXT_EXCLUSION_RIBBON_BUTTON_BAR = wxID_HIGHEST + 3;
    constexpr static wxWindowID ID_NUMERALS_RIBBON_BUTTON_BAR = wxID_HIGHEST + 4;
    constexpr static wxWindowID ID_PROJECT_RIBBON_BUTTON_BAR = wxID_HIGHEST + 5;
    constexpr static wxWindowID ID_VIEW_RIBBON_BUTTON_BAR = wxID_HIGHEST + 6;
    constexpr static wxWindowID ID_DOCUMENT_RIBBON_BUTTON_BAR = wxID_HIGHEST + 7;
    constexpr static wxWindowID ID_CLIPBOARD_RIBBON_BUTTON_BAR = wxID_HIGHEST + 8;

    constexpr static wxWindowID ID_EDIT_RIBBON_LIST_PANEL = wxID_HIGHEST + 9;
    // HTML window
    constexpr static wxWindowID ID_EDIT_RIBBON_SUMMARY_REPORT_PANEL = wxID_HIGHEST + 10;
    constexpr static wxWindowID ID_EDIT_RIBBON_EXPLANATION_LIST_PANEL = wxID_HIGHEST + 11;
    // formatted text control
    constexpr static wxWindowID ID_EDIT_RIBBON_REPORT_PANEL = wxID_HIGHEST + 12;
    constexpr static wxWindowID ID_EDIT_RIBBON_STATS_LIST_PANEL = wxID_HIGHEST + 13;
    constexpr static wxWindowID ID_EDIT_RIBBON_STATS_SUMMARY_REPORT_PANEL = wxID_HIGHEST + 14;
    constexpr static wxWindowID ID_EDIT_RIBBON_LIST_SIMPLE_PANEL = wxID_HIGHEST + 15;
    constexpr static wxWindowID ID_EDIT_RIBBON_LIST_SIMPLE_WITH_SUM_PANEL = wxID_HIGHEST + 16;
    constexpr static wxWindowID ID_EDIT_RIBBON_BAR_CHART_PANEL = wxID_HIGHEST + 17;
    constexpr static wxWindowID ID_EDIT_RIBBON_HISTOGRAM_PANEL = wxID_HIGHEST + 18;
    constexpr static wxWindowID ID_EDIT_RIBBON_BOX_PLOT_PANEL = wxID_HIGHEST + 19;
    constexpr static wxWindowID ID_EDIT_RIBBON_PIE_CHART_PANEL = wxID_HIGHEST + 20;
    constexpr static wxWindowID ID_EDIT_RIBBON_LIX_GERMAN_PANEL = wxID_HIGHEST + 21;
    constexpr static wxWindowID ID_EDIT_RIBBON_FRY_PANEL = wxID_HIGHEST + 22;
    constexpr static wxWindowID ID_EDIT_RIBBON_RAYGOR_PANEL = wxID_HIGHEST + 23;
    constexpr static wxWindowID ID_EDIT_RIBBON_SCHWARTZ_PANEL = wxID_HIGHEST + 24;
    constexpr static wxWindowID ID_EDIT_RIBBON_FLESCH_PANEL = wxID_HIGHEST + 25;
    constexpr static wxWindowID ID_EDIT_RIBBON_LIST_SIMPLE_WITH_SUM_AND_EXCLUDE_PANEL =
        wxID_HIGHEST + 26;
    constexpr static wxWindowID ID_EDIT_RIBBON_GRAPH_PANEL = wxID_HIGHEST + 27;
    constexpr static wxWindowID ID_EDIT_RIBBON_LIST_CSVSS_PANEL = wxID_HIGHEST + 28;
    constexpr static wxWindowID ID_EDIT_RIBBON_LIST_TEST_SCORES_PANEL = wxID_HIGHEST + 29;
    constexpr static wxWindowID ID_EDIT_RIBBON_HISTOGRAM_BATCH_PANEL = wxID_HIGHEST + 30;
    constexpr static wxWindowID ID_EDIT_RIBBON_WORDCLOUD_PANEL = wxID_HIGHEST + 31;
    constexpr static wxWindowID ID_EDIT_RIBBON_SYLLABLE_HISTOGRAM_PANEL = wxID_HIGHEST + 32;
    constexpr static wxWindowID ID_EDIT_RIBBON_GENERAL_READABILITY_GRAPH_PANEL = wxID_HIGHEST + 33;
    constexpr static wxWindowID ID_EDIT_RIBBON_DB2_PANEL = wxID_HIGHEST + 34;
    constexpr static wxWindowID ID_EDIT_RIBBON_LIX_PANEL = wxID_HIGHEST + 35;
    constexpr static wxWindowID ID_EDIT_RIBBON_PLAIN_LANGUAGE_GUIDE_PANEL = wxID_HIGHEST + 36;

    IdRangeLock CUSTOM_TEST_RANGE;
    IdRangeLock EXAMPLE_RANGE;
    IdRangeLock TEST_BUNDLE_RANGE;
    IdRangeLock PLAIN_LANGUAGE_GUIDE_LIST_RANGE;
    IdRangeLock REPORT_THEME_RANGE;

    wxMenu m_fileOpenMenu;
    wxMenu m_printMenu;
    wxMenu m_exampleMenu;
    wxMenu m_customTestsMenu;
    wxMenu m_wordListMenu;
    wxMenu m_blankGraphMenu;
    wxMenu* m_customTestsRegularMenu{ nullptr };
    wxMenu m_testsBundleMenu;
    wxMenu* m_testsBundleRegularMenu{ nullptr };

    /// @returns The script workbench (hosted in the Developer ribbon tab).
    [[nodiscard]]
    ScriptWorkbenchPanel* GetScriptWorkbench() noexcept
        {
        return m_scriptWorkbench;
        }

    /// @returns The Developer ribbon tab page.
    [[nodiscard]]
    wxRibbonPage* GetDeveloperRibbonPage() const noexcept
        {
        return m_developerRibbonPage;
        }

    /// @returns @c true if the Developer ribbon tab is currently the active page.
    [[nodiscard]]
    bool IsDeveloperTabActive() const noexcept
        {
        return (GetRibbon() != nullptr && GetDeveloperRibbonPage() != nullptr &&
                GetRibbon()->GetActivePage() ==
                    GetRibbon()->GetPageNumber(GetDeveloperRibbonPage()));
        }

    /// @returns The Home ribbon tab page.
    [[nodiscard]]
    wxRibbonPage* GetHomeRibbonPage() const noexcept
        {
        return m_homeRibbonPage;
        }

    /// @brief Show MainFrame, switch the ribbon to the Developer tab,
    ///     and focus the script workbench.
    void ActivateScriptWorkbench() override;

    /// @brief Show MainFrame and switch the ribbon to the Home tab.
    void ActivateHomePage();

    /// @returns The Log ribbon tab page.
    [[nodiscard]]
    wxRibbonPage* GetLogRibbonPage() const noexcept
        {
        return m_logRibbonPage;
        }

    /// @returns @c true if the Log ribbon tab is currently the active page.
    [[nodiscard]]
    bool IsLogTabActive() const noexcept
        {
        return (GetRibbon() != nullptr && GetLogRibbonPage() != nullptr &&
                GetRibbon()->GetActivePage() == GetRibbon()->GetPageNumber(GetLogRibbonPage()));
        }

    /// @brief Show MainFrame, switch the ribbon to the Log tab, and refresh the log list.
    void ActivateLogTab();

    /// @brief Enables or disables log auto-refresh, syncing the ribbon button and timer.
    void SetLogAutoRefresh(bool enable);

    /// @brief Redisplays the reports of all open projects if @c previousReportTheme differs
    ///     from the currently configured report theme.
    static void RefreshOpenProjectsIfThemeChanged(const wxString& previousReportTheme);

  private:
    /// @brief Creates a new standard project from an arbitrary document (i.e., not
    ///     one of the app's own project file formats).
    void CreateStandardProjectFromDocument(const wxString& path);

    static std::map<int, wxString> m_testBundleMenuIds;
    static std::map<int, wxString> m_customTestMenuIds;
    static std::map<int, wxString> m_examplesMenuIds;
    static std::map<int, wxString> m_plainLanguageGuideListMenuIds;
    static std::map<int, wxString> m_reportThemeMenuIds;

    std::vector<wxBitmapBundle> m_projectSideBarImageList;

    wxStartPage* m_startPage{ nullptr };
    ScriptWorkbenchPanel* m_scriptWorkbench{ nullptr };
    wxPanel* m_logPanel{ nullptr };
    Wisteria::UI::ListCtrlEx* m_logListCtrl{ nullptr };
    std::shared_ptr<Wisteria::UI::ListCtrlExDataProvider> m_logDataProvider;
    wxTimer m_logAutoRefreshTimer;
    bool m_logAutoRefresh{ false };
    wxRibbonButtonBar* m_logEditButtonBar{ nullptr };
    wxRibbonPage* m_homeRibbonPage{ nullptr };
    wxRibbonPage* m_developerRibbonPage{ nullptr };
    wxRibbonPage* m_logRibbonPage{ nullptr };

    wxDECLARE_CLASS(MainFrame);
    };

// Define a new application
class ReadabilityApp final : public Wisteria::UI::BaseApp
    {
  public:
    // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp) RNG is initialized later correctly
    ReadabilityApp() { SetClassName(_READSTUDIO_APP_RDNS_IDENTIFIER); }

    ReadabilityApp(const ReadabilityApp&) = delete;
    ReadabilityApp& operator=(const ReadabilityApp&) = delete;

    bool OnInit() final;
    int OnExit() final;

    void OnInitCmdLine(wxCmdLineParser& cmdParser) final;
    bool OnCmdLineParsed(wxCmdLineParser& cmdParser) final;
#ifdef __WXOSX__
    void MacOpenFiles(const wxArrayString& files) final;
    /// @brief Connects a menu bar's Quit item to OnQuitMenu().
    /// @param menuBar The menu bar to connect.
    void BindQuitMenu(wxMenuBar* menuBar);
    /// @brief Closes the open projects, then quits the application.
    /// @param event The menu event (unused).
    void OnQuitMenu([[maybe_unused]] wxCommandEvent& event);
#endif
    void LoadInterface();
    void LoadMenus();
    /// @brief Connects the Tell Me features to their commands and loads them.
    void RegisterTellMeFeatures();

    /// @brief Constructs the options handler.
    /// @warning This must be called after `BaseApp::OnInit()` has be called
    ///     so the construction of system fonts and colors are safe.
    void CreateAppOptions() { m_appOptions = std::make_unique<ReadabilityAppOptions>(); }

    [[nodiscard]]
    MainFrame* GetMainFrameEx() noexcept
        {
        return dynamic_cast<MainFrame*>(GetMainFrame());
        }

    [[nodiscard]]
    wxString GetAppVersion() const
        {
        return _READSTUDIO_PROGRAM_VERSION;
        }

    void EditCustomTest(CustomReadabilityTest& selectedTest);

    /// web harvester info
    [[nodiscard]]
    wxArrayString GetLastSelectedWebPages() const
        {
        return m_lastSelectedWebPages;
        }

    void SetLastSelectedWebPages(const wxArrayString& webpages)
        {
        m_lastSelectedWebPages = webpages;
        }

    [[nodiscard]]
    wxString GetLastSelectedDocFilter() const
        {
        return m_lastSelectedDocFilter;
        }

    void SetLastSelectedDocFilter(const wxString& filter) { m_lastSelectedDocFilter = filter; }

    /// @brief Whether the next new (standard) project document created via @c wxDOC_NEW
    ///     should run the project wizard, even for a file path that would normally
    ///     bypass it.
    /// @details Consumed (and reset) by ProjectDoc::OnCreate() the next time it runs.
    [[nodiscard]]
    bool IsForcingProjectWizard() const noexcept
        {
        return m_forceProjectWizard;
        }

    void SetForceProjectWizard(const bool force) noexcept { m_forceProjectWizard = force; }

    /// @returns The full paths of the bundled, user-selectable report themes.
    [[nodiscard]]
    wxArrayString GetAvailableReportThemeFiles();

    /// @brief Converts a report theme's filename to a display label
    ///     (e.g., "oceanic.css" -> "Oceanic").
    [[nodiscard]]
    static wxString ThemeFileNameToLabel(const wxString& fileName)
        {
        wxString label{ wxFileName{ fileName }.GetName() };
        label.Replace(L"-", L" ");
        return label.Capitalize();
        }

    /// @brief Converts a report theme's display label back to its filename
    ///     (e.g., "Oceanic" -> "oceanic.css").
    [[nodiscard]]
    static wxString ThemeLabelToFileName(const wxString& label)
        {
        wxString fileName{ label.Lower() };
        fileName.Replace(L" ", L"-");
        fileName += L".css";
        return fileName;
        }

    [[nodiscard]]
    std::unique_ptr<ReadabilityAppOptions>& GetAppOptions() noexcept
        {
        wxASSERT_MSG(m_appOptions, L"Call CreateAppOptions() to construct this interface!");
        return m_appOptions;
        }

    [[nodiscard]]
    WebHarvester& GetWebHarvester() noexcept
        {
        return m_webHarvester;
        }

    enum class RibbonType
        {
        MainFrameRibbon,
        StandardProjectRibbon,
        BatchProjectRibbon
        };

    // UI initializers
    void InitStartPage();
    void InitProjectSidebar();

    /// @brief Applies the currently active report theme's accent color to a sidebar's
    ///     selection and hover-highlight colors.
    /// @param sideBar The sidebar to update.
    void ApplyThemeToSideBar(Wisteria::UI::SideBar* sideBar) override;

    // ribbon creation
    Wisteria::UI::SideBar* CreateSideBar(wxWindow* frame, const wxWindowID id);
    wxRibbonBar* CreateRibbon(wxWindow* frame, const wxDocument* doc);
    /// @brief Creates the backstage view (shown by a project ribbon's File tab).
    /// @param parent The parent window (the same parent as the ribbon).
    /// @param ribbon The ribbon to connect the backstage to.
    /// @param content The window that the backstage temporarily replaces.
    /// @param doc The project that the backstage acts on.
    /// @returns The backstage, which the caller must add to the same sizer as the ribbon.
    wxBackstage* CreateBackstage(wxWindow* parent, wxRibbonBar* ribbon, wxWindow* content,
                                 wxDocument* doc);
    wxRibbonPage* LoadRibbonHomePage(wxRibbonBar* ribbon, RibbonType rtype, const wxDocument* doc);
    void LoadRibbonHomePageListSection(wxRibbonPage* homePage);
    void LoadRibbonHomePageExplanationListSection(wxRibbonPage* homePage);
    void LoadRibbonHomePageTextWindowSection(wxRibbonPage* homePage);
    void LoadRibbonHomePageHtmlReportSection(wxRibbonPage* homePage);
    void LoadRibbonHomePageStatisticsReportSection(wxRibbonPage* homePage);
    void LoadRibbonHomePagePlainLanguageGuideSection(wxRibbonPage* homePage);
    void LoadRibbonHomePageGraphSection(wxRibbonPage* homePage, const wxDocument* doc);
    wxRibbonPage* LoadRibbonDocumentPage(wxRibbonBar* ribbon, RibbonType rtype);
    wxRibbonPage* LoadRibbonReadabilityPage(wxRibbonBar* ribbon, RibbonType rtype);
    wxRibbonPage* LoadRibbonToolsPage(wxRibbonBar* ribbon, RibbonType rtype);
    void LoadRibbonDeveloperPage(wxRibbonBar* ribbon);
    void LoadRibbonLogPage(wxRibbonBar* ribbon);
    wxRibbonPage* LoadRibbonHelpPage(wxRibbonBar* ribbon);

    // menu creation
    void FillPrintMenu(wxMenu& printMenu);
    static void FillGradeScalesMenu(wxMenu& menu);
    static void FillWordListsMenu(wxMenu& wordListMenu);
    static void FillBlankGraphsMenu(wxMenu& blankGraphsMenu);

    void ReadLogIntoListCtrl(Wisteria::UI::ListCtrlEx* listCtrl);

    /// Adds a list of words to the custom dictionary
    ///     (based on language of the project that it is coming from).
    void AddWordsToDictionaries(const wxArrayString& theWords,
                                const readability::test_language lang) const;
    void EditDictionary(const readability::test_language lang);
    /// This is just used for testing purposes, to validate that the word lists
    /// are properly presorted.
    static bool VerifyWordLists();

    void RemoveAllCustomTestBundles();

    /// @returns The DPI scaling factor (e.g., can be 2 on HiDPI displays).
    ///     This is a convenient way of getting this value when a window isn't
    ///     available.
    [[nodiscard]]
    double GetDPIScaleFactor() const noexcept
        {
        return m_dpiScaleFactor;
        }

    void AddSplashscreenImagePath(const wxString& imagePath)
        {
        m_splashscreenImagePaths.Add(imagePath);
        }

    /** @returns A bitmap from the resource manager, scaling it to the system's DPI.
        @param image The path to the image from the resource manager (e.g.,
            "ribbon/logo.png").
        @param type The image type of @c image.
        @param imageSize The size of the image (in pixels).\n
            This function will scale this according to the system's DPI.*/
    [[nodiscard]]
    wxBitmap GetScaledImage(const wxString& image, const wxBitmapType type = wxBITMAP_TYPE_PNG,
                            const wxSize imageSize = wxSize{ 32, 32 })
        {
        wxASSERT_MSG(GetMainFrame(), L"Main frame is null in GetScaledImage()!");
        if (GetMainFrame() == nullptr)
            {
            return wxNullBitmap;
            }
#ifndef __WXMSW__
        // For example, 2.0 on Retina
        const double scaling = GetMainFrame()->GetContentScaleFactor();

        const wxSize scaledSize{ static_cast<int>(std::lround(imageSize.GetWidth() * scaling)),
                                 static_cast<int>(std::lround(imageSize.GetHeight() * scaling)) };
#else
        const wxSize scaledSize = GetMainFrame()->FromDIP(imageSize);
#endif
        wxBitmap bmp = GetResourceManager().GetBitmap(image, type);

        // Only resize if being downscaled. If the original image is smaller than
        // the requested size, then return the original image (i.e., don't upscale it).
        const auto [width, height] = geometry::downscaled_size(
            std::make_pair(bmp.GetLogicalWidth(), bmp.GetLogicalHeight()),
            std::make_pair(scaledSize.GetWidth(), scaledSize.GetHeight()));

        wxBitmap::Rescale(bmp, wxSize{ static_cast<int>(width), static_cast<int>(height) });
#ifndef __WXMSW__
        bmp.SetScaleFactor(scaling);
#endif
        return bmp;
        }

    [[nodiscard]]
    const wxArrayString& GetSplashscreenPaths() const noexcept
        {
        return m_splashscreenImagePaths;
        }

    /// @returns The bare filenames (e.g., "programming-en.txt") of the bundled
    ///     Plain Language Guide phrase lists stored in the word-list archive, sorted.
    ///     Cached when the word lists are loaded.
    [[nodiscard]]
    const wxArrayString& GetPlainLanguageGuideListFileNames() const noexcept
        {
        return m_plainLanguageGuideListFileNames;
        }

    /// @brief Returns a bundled Plain Language Guide phrase list.
    /// @param listFileName The bare filename of the list (e.g., "programming-en.txt").
    /// @returns The parsed phrase collection, or null if there is no such list.
    [[nodiscard]]
    std::shared_ptr<const grammar::plain_language_phrase_collection>
    GetPlainLanguageGuideList(const wxString& listFileName) const;

    /// @returns A random number generator engine for use in calls to
    /// std::uniform_xxx().
    [[nodiscard]]
    std::mt19937_64& GetRandomNumberEngine() noexcept
        {
        return m_mersenneTwister;
        }

    void ShowSplashscreen();

    [[nodiscard]]
    const std::map<wxString, wxString>& GetShapeMap() const noexcept
        {
        return m_shapeMap;
        }

    [[nodiscard]]
    const std::map<wxString, wxString>& GetGraphColorSchemeMap() const noexcept
        {
        return m_colorSchemeMap;
        }

  private:
    PreAppInitOptions m_preInitOptions;
    std::unique_ptr<ReadabilityAppOptions> m_appOptions{ nullptr };
    bool LoadWordLists(const wxString& AppSettingFolderPath);
    wxArrayString m_lastSelectedWebPages;
    wxString m_lastSelectedDocFilter;
    bool m_forceProjectWizard{ false };
    wxString m_CustomEnglishDictionaryPath;
    wxString m_CustomSpanishDictionaryPath;
    wxString m_CustomGermanDictionaryPath;
    double m_dpiScaleFactor{ 1.0 };
    wxArrayString m_splashscreenImagePaths;
    wxArrayString m_plainLanguageGuideListFileNames;
    // parsed Plain Language Guide lists, cached by filename the first time they are requested
    std::map<wxString, std::shared_ptr<const grammar::plain_language_phrase_collection>>
        m_plainLanguageGuideLists;
    WebHarvester m_webHarvester;
    std::mt19937_64 m_mersenneTwister;

    std::map<wxString, wxString> m_shapeMap;
    std::map<wxString, wxString> m_colorSchemeMap;

    std::vector<wxString> m_commandLineFilesToOpen;
    };

#endif // RS_MAIN_APP_H
