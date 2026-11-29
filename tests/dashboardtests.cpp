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

#include "../src/projects/dashboard_data.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

// clang-format off
// NOLINTBEGIN

using namespace readability;

static DashboardTestResult MakeGrade(const std::wstring& id, const double grade)
    {
    DashboardTestResult result;
    result.m_id = id;
    result.m_testType = readability_test_type::grade_level;
    result.m_gradeLevel = grade;
    return result;
    }

static DashboardTestResult MakeIndex(const std::wstring& id, const double index)
    {
    DashboardTestResult result;
    result.m_id = id;
    result.m_testType = readability_test_type::index_value;
    result.m_indexScore = index;
    return result;
    }

static DashboardTestResult MakeCloze(const std::wstring& id, const double cloze)
    {
    DashboardTestResult result;
    result.m_id = id;
    result.m_testType = readability_test_type::predicted_cloze_score;
    result.m_clozeScore = cloze;
    return result;
    }

TEST_CASE("Dashboard bad score", "[dashboard]")
    {
    SECTION("Grade level threshold")
        {
        CHECK_FALSE(DashboardData::IsScoreBad(MakeGrade(L"a", 8.9)));
        CHECK(DashboardData::IsScoreBad(MakeGrade(L"a", 9.0)));
        CHECK(DashboardData::IsScoreBad(MakeGrade(L"a", 14.2)));
        }

    SECTION("Grade level from mixed types")
        {
        auto result = MakeGrade(L"a", 10);
        result.m_testType = readability_test_type::index_value_and_grade_level;
        result.m_indexScore = 75;
        CHECK(DashboardData::IsScoreBad(result));
        result.m_testType = readability_test_type::grade_level_and_predicted_cloze_score;
        result.m_clozeScore = 60;
        CHECK(DashboardData::IsScoreBad(result));
        }

    SECTION("Cloze threshold")
        {
        CHECK_FALSE(DashboardData::IsScoreBad(MakeCloze(L"a", 50)));
        CHECK(DashboardData::IsScoreBad(MakeCloze(L"a", DashboardData::BAD_CLOZE_SCORE - 1)));
        }

    SECTION("Index only is neutral without a goal")
        {
        // index scales differ in direction between tests, so no default threshold
        CHECK_FALSE(DashboardData::IsScoreBad(MakeIndex(L"a", 5)));
        CHECK_FALSE(DashboardData::IsScoreBad(MakeIndex(L"a", 95)));
        }

    SECTION("Goal overrides default threshold")
        {
        auto result = MakeGrade(L"a", 12);
        result.m_goalPassed = true;
        CHECK_FALSE(DashboardData::IsScoreBad(result));

        result = MakeGrade(L"a", 4);
        result.m_goalPassed = false;
        CHECK(DashboardData::IsScoreBad(result));

        auto indexResult = MakeIndex(L"a", 40);
        indexResult.m_goalPassed = false;
        CHECK(DashboardData::IsScoreBad(indexResult));
        }

    SECTION("NaN scores are not bad")
        {
        CHECK_FALSE(DashboardData::IsScoreBad(
            MakeGrade(L"a", std::numeric_limits<double>::quiet_NaN())));
        CHECK_FALSE(DashboardData::IsScoreBad(
            MakeCloze(L"a", std::numeric_limits<double>::quiet_NaN())));
        }
    }

TEST_CASE("Dashboard primary test", "[dashboard]")
    {
    const std::vector<DashboardTestResult> results{ MakeIndex(L"flesch-test", 60),
                                                    MakeGrade(L"fog", 11),
                                                    MakeGrade(L"smog", 12) };

    SECTION("First ranked ID found")
        {
        const auto pos = DashboardData::SelectPrimaryTest({ L"smog", L"fog" }, results);
        REQUIRE(pos.has_value());
        CHECK(results[pos.value()].m_id == L"smog");
        }

    SECTION("Skips ranked IDs not in results")
        {
        const auto pos = DashboardData::SelectPrimaryTest({ L"ari", L"fog" }, results);
        REQUIRE(pos.has_value());
        CHECK(results[pos.value()].m_id == L"fog");
        }

    SECTION("Ranking is case insensitive")
        {
        const auto pos = DashboardData::SelectPrimaryTest({ L"SMOG" }, results);
        REQUIRE(pos.has_value());
        CHECK(results[pos.value()].m_id == L"smog");
        }

    SECTION("No ranked match selects nothing")
        {
        CHECK_FALSE(DashboardData::SelectPrimaryTest({ L"ari" }, results).has_value());
        CHECK_FALSE(DashboardData::SelectPrimaryTest({}, results).has_value());
        }

    SECTION("Index-only results can be ranked")
        {
        const std::vector<DashboardTestResult> indexOnly{ MakeIndex(L"flesch-test", 60),
                                                          MakeCloze(L"bormuth", 40) };
        const auto pos = DashboardData::SelectPrimaryTest({ L"ari", L"bormuth" }, indexOnly);
        REQUIRE(pos.has_value());
        CHECK(indexOnly[pos.value()].m_id == L"bormuth");
        }

    SECTION("Empty results")
        {
        CHECK_FALSE(DashboardData::SelectPrimaryTest({ L"fog" }, {}).has_value());
        }
    }

TEST_CASE("Dashboard favorite graph", "[dashboard]")
    {
    SECTION("First ranked graph available")
        {
        const auto graph = DashboardData::SelectFavoriteGraph(
            { L"fry-test", L"raygor-test" }, { L"raygor-test", L"fry-test" });
        REQUIRE(graph.has_value());
        CHECK(graph.value() == L"fry-test");
        }

    SECTION("Skips ranked graphs not available")
        {
        const auto graph = DashboardData::SelectFavoriteGraph(
            { L"fry-test", L"raygor-test" }, { L"frase", L"raygor-test" });
        REQUIRE(graph.has_value());
        CHECK(graph.value() == L"raygor-test");
        }

    SECTION("No ranked graph available selects nothing")
        {
        CHECK_FALSE(DashboardData::SelectFavoriteGraph({ L"fry-test" },
                                                       { L"frase", L"inflesz-test" })
                        .has_value());
        CHECK_FALSE(
            DashboardData::SelectFavoriteGraph({}, { L"frase", L"inflesz-test" }).has_value());
        }

    SECTION("No graphs available")
        {
        CHECK_FALSE(DashboardData::SelectFavoriteGraph({ L"fry-test" }, {}).has_value());
        CHECK_FALSE(DashboardData::SelectFavoriteGraph({}, {}).has_value());
        }
    }

TEST_CASE("Dashboard rankings", "[dashboard]")
    {
    DashboardRankings rankings;
    rankings.m_englishReadabilityGraphs = { L"fry-graph" };
    rankings.m_spanishReadabilityGraphs = { L"frase-graph" };
    rankings.m_germanReadabilityGraphs = { L"schwartz" };

    SECTION("Graphs by language")
        {
        CHECK(rankings.GetReadabilityGraphs(test_language::english_test) ==
              std::vector<std::wstring>{ L"fry-graph" });
        CHECK(rankings.GetReadabilityGraphs(test_language::spanish_test) ==
              std::vector<std::wstring>{ L"frase-graph" });
        CHECK(rankings.GetReadabilityGraphs(test_language::german_test) ==
              std::vector<std::wstring>{ L"schwartz" });
        }

    SECTION("Other languages use the English graph rankings")
        {
        CHECK(rankings.GetReadabilityGraphs(test_language::french_test) ==
              std::vector<std::wstring>{ L"fry-graph" });
        CHECK(rankings.GetReadabilityGraphs(test_language::russian_test) ==
              std::vector<std::wstring>{ L"fry-graph" });
        CHECK(rankings.GetReadabilityGraphs(test_language::unknown_language) ==
              std::vector<std::wstring>{ L"fry-graph" });
        }

    SECTION("Editable by language")
        {
        rankings.GetReadabilityGraphs(test_language::german_test).push_back(L"german-lix-gauge");
        CHECK(rankings.m_germanReadabilityGraphs ==
              std::vector<std::wstring>{ L"schwartz", L"german-lix-gauge" });
        }

    SECTION("Tests by language")
        {
        rankings.m_englishTests = { L"fog" };
        rankings.m_spanishTests = { L"sol-spanish" };
        rankings.m_germanTests = { L"amstad" };
        CHECK(rankings.GetTests(test_language::english_test) ==
              std::vector<std::wstring>{ L"fog" });
        CHECK(rankings.GetTests(test_language::spanish_test) ==
              std::vector<std::wstring>{ L"sol-spanish" });
        CHECK(rankings.GetTests(test_language::german_test) ==
              std::vector<std::wstring>{ L"amstad" });
        // other languages use the English test rankings
        CHECK(rankings.GetTests(test_language::french_test) ==
              std::vector<std::wstring>{ L"fog" });
        rankings.GetTests(test_language::spanish_test).push_back(L"frase");
        CHECK(rankings.m_spanishTests ==
              std::vector<std::wstring>{ L"sol-spanish", L"frase" });
        }

    SECTION("Equality")
        {
        auto other = rankings;
        CHECK(other == rankings);
        other.m_germanTests = { L"amstad" };
        CHECK_FALSE(other == rankings);
        }
    }

TEST_CASE("Dashboard percentage", "[dashboard]")
    {
    CHECK_THAT(DashboardData::Percentage(25, 200), Catch::Matchers::WithinRel(12.5, 1e-6));
    CHECK_THAT(DashboardData::Percentage(0, 200), Catch::Matchers::WithinAbs(0.0, 1e-6));
    // empty document
    CHECK_THAT(DashboardData::Percentage(0, 0), Catch::Matchers::WithinAbs(0.0, 1e-6));
    }

// NOLINTEND
// clang-format on
