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
        CHECK_FALSE(DashboardData::IsScoreBad(MakeCloze(L"a", DashboardData::BAD_CLOZE_SCORE)));
        CHECK(DashboardData::IsScoreBad(MakeCloze(L"a", DashboardData::BAD_CLOZE_SCORE - 1)));
        CHECK(DashboardData::IsScoreBad(MakeCloze(L"a", 10)));
        CHECK(DashboardData::ReviewScore(MakeCloze(L"a", 50)).has_value());
        }

    SECTION("Flesch scale threshold")
        {
        // standard (60-69) or easier is fine, fairly difficult (59 or below) is bad
        CHECK_FALSE(DashboardData::IsScoreBad(MakeIndex(L"flesch-test", 60)));
        CHECK_FALSE(DashboardData::IsScoreBad(MakeIndex(L"flesch-test", 95)));
        CHECK(DashboardData::IsScoreBad(MakeIndex(L"flesch-test", 59)));
        CHECK(DashboardData::IsScoreBad(MakeIndex(L"flesch-test", 5)));
        CHECK(DashboardData::IsScoreBad(MakeIndex(L"amstad", 40)));
        CHECK(DashboardData::IsScoreBad(MakeIndex(L"farr-jenkins-paterson", 40)));
        CHECK(DashboardData::IsScoreBad(MakeIndex(L"danielson-bryan-2", 40)));
        CHECK(DashboardData::ReviewScore(MakeIndex(L"flesch-test", 60)).has_value());
        }

    SECTION("Other index scores are not reviewed without a goal")
        {
        // index scales differ in direction between tests, so no default threshold
        CHECK_FALSE(DashboardData::IsScoreBad(MakeIndex(L"a", 5)));
        CHECK_FALSE(DashboardData::IsScoreBad(MakeIndex(L"a", 95)));
        CHECK_FALSE(DashboardData::ReviewScore(MakeIndex(L"a", 5)).has_value());
        CHECK_FALSE(
            DashboardData::ReviewScore(
                MakeIndex(L"flesch-test", std::numeric_limits<double>::quiet_NaN())).has_value());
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

    SECTION("Missing grade level is not reviewed by another score")
        {
        auto result = MakeGrade(L"flesch-test", std::numeric_limits<double>::quiet_NaN());
        result.m_testType = readability::readability_test_type::index_value_and_grade_level;
        // a difficult Flesch score
        result.m_indexScore = 20;
        CHECK_FALSE(DashboardData::ReviewScore(result).has_value());
        result.m_testType =
            readability::readability_test_type::grade_level_and_predicted_cloze_score;
        // a difficult cloze score
        result.m_clozeScore = 10;
        CHECK_FALSE(DashboardData::ReviewScore(result).has_value());
        }
    }

TEST_CASE("Dashboard featured tests", "[dashboard]")
    {
    const std::vector<DashboardTestResult> results{ MakeIndex(L"flesch-test", 60),
                                                    MakeGrade(L"fog", 11),
                                                    MakeGrade(L"smog", 12) };

    SECTION("Top two ranked IDs found, in ranked order")
        {
        const auto featured =
            DashboardData::SelectFeaturedTests({ L"smog", L"fog", L"flesch-test" }, results);
        REQUIRE(featured.size() == 2);
        CHECK(results[featured[0]].m_id == L"smog");
        CHECK(results[featured[1]].m_id == L"fog");
        }

    SECTION("Skips ranked IDs not in results")
        {
        const auto featured =
            DashboardData::SelectFeaturedTests({ L"ari", L"fog", L"lix", L"smog" }, results);
        REQUIRE(featured.size() == 2);
        CHECK(results[featured[0]].m_id == L"fog");
        CHECK(results[featured[1]].m_id == L"smog");
        }

    SECTION("Only one ranked ID found")
        {
        const auto featured = DashboardData::SelectFeaturedTests({ L"ari", L"fog" }, results);
        REQUIRE(featured.size() == 1);
        CHECK(results[featured[0]].m_id == L"fog");
        }

    SECTION("Duplicate ranked IDs are only featured once")
        {
        const auto featured =
            DashboardData::SelectFeaturedTests({ L"fog", L"FOG", L"smog" }, results);
        REQUIRE(featured.size() == 2);
        CHECK(results[featured[0]].m_id == L"fog");
        CHECK(results[featured[1]].m_id == L"smog");
        }

    SECTION("Ranking is case insensitive")
        {
        const auto featured = DashboardData::SelectFeaturedTests({ L"SMOG" }, results);
        REQUIRE(featured.size() == 1);
        CHECK(results[featured[0]].m_id == L"smog");
        }

    SECTION("No ranked match selects nothing")
        {
        CHECK(DashboardData::SelectFeaturedTests({ L"ari" }, results).empty());
        CHECK(DashboardData::SelectFeaturedTests({}, results).empty());
        }

    SECTION("Index-only results can be ranked")
        {
        const std::vector<DashboardTestResult> indexOnly{ MakeIndex(L"flesch-test", 60),
                                                          MakeCloze(L"bormuth", 40) };
        const auto featured =
            DashboardData::SelectFeaturedTests({ L"ari", L"bormuth", L"flesch-test" }, indexOnly);
        REQUIRE(featured.size() == 2);
        CHECK(indexOnly[featured[0]].m_id == L"bormuth");
        CHECK(indexOnly[featured[1]].m_id == L"flesch-test");
        }

    SECTION("Empty results")
        {
        CHECK(DashboardData::SelectFeaturedTests({ L"fog" }, {}).empty());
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

    SECTION("Statistical graphs affect equality")
        {
        auto other = rankings;
        other.m_statisticalGraphs = { L"sentence-box-plot", L"syllable-pie-chart" };
        CHECK_FALSE(other == rankings);
        rankings.m_statisticalGraphs = other.m_statisticalGraphs;
        CHECK(other == rankings);
        }
    }

TEST_CASE("Dashboard percentage", "[dashboard]")
    {
    CHECK_THAT(DashboardData::Percentage(25, 200), Catch::Matchers::WithinRel(12.5, 1e-6));
    CHECK_THAT(DashboardData::Percentage(0, 200), Catch::Matchers::WithinAbs(0.0, 1e-6));
    // empty document
    CHECK_THAT(DashboardData::Percentage(0, 0), Catch::Matchers::WithinAbs(0.0, 1e-6));
    }

TEST_CASE("Dashboard score summary", "[dashboard]")
    {
    SECTION("Odd count")
        {
        const auto summary = DashboardData::SummarizeScores({ 9, 5, 7 });
        CHECK(summary.m_count == 3);
        CHECK_THAT(summary.m_mean, Catch::Matchers::WithinRel(7.0, 1e-6));
        CHECK_THAT(summary.m_median, Catch::Matchers::WithinRel(7.0, 1e-6));
        CHECK_THAT(summary.m_min, Catch::Matchers::WithinRel(5.0, 1e-6));
        CHECK_THAT(summary.m_max, Catch::Matchers::WithinRel(9.0, 1e-6));
        }

    SECTION("Even count")
        {
        const auto summary = DashboardData::SummarizeScores({ 4, 10, 6, 12 });
        CHECK(summary.m_count == 4);
        CHECK_THAT(summary.m_mean, Catch::Matchers::WithinRel(8.0, 1e-6));
        CHECK_THAT(summary.m_median, Catch::Matchers::WithinRel(8.0, 1e-6));
        CHECK_THAT(summary.m_min, Catch::Matchers::WithinRel(4.0, 1e-6));
        CHECK_THAT(summary.m_max, Catch::Matchers::WithinRel(12.0, 1e-6));
        }

    SECTION("Invalid scores are skipped")
        {
        const auto summary = DashboardData::SummarizeScores(
            { std::numeric_limits<double>::quiet_NaN(), 3, 5,
              std::numeric_limits<double>::infinity() });
        CHECK(summary.m_count == 2);
        CHECK_THAT(summary.m_mean, Catch::Matchers::WithinRel(4.0, 1e-6));
        CHECK_THAT(summary.m_min, Catch::Matchers::WithinRel(3.0, 1e-6));
        CHECK_THAT(summary.m_max, Catch::Matchers::WithinRel(5.0, 1e-6));
        }

    SECTION("No scores")
        {
        for (const auto& summary :
             { DashboardData::SummarizeScores({}),
               DashboardData::SummarizeScores({ std::numeric_limits<double>::quiet_NaN() }) })
            {
            CHECK(summary.m_count == 0);
            CHECK_FALSE(std::isfinite(summary.m_mean));
            CHECK_FALSE(std::isfinite(summary.m_median));
            CHECK_FALSE(std::isfinite(summary.m_min));
            CHECK_FALSE(std::isfinite(summary.m_max));
            }
        }
    }

TEST_CASE("Dashboard difficult count", "[dashboard]")
    {
    CHECK(DashboardData::CountDifficult({}) == 0);
    CHECK(DashboardData::CountDifficult({ MakeGrade(L"a", 12), MakeGrade(L"a", 6),
                                          MakeGrade(L"a", 9),
                                          MakeGrade(L"a", std::numeric_limits<double>::quiet_NaN()) }) == 2);
    auto passed = MakeGrade(L"a", 14);
    passed.m_goalPassed = true;
    CHECK(DashboardData::CountDifficult({ passed }) == 0);
    }

TEST_CASE("Dashboard main score", "[dashboard]")
    {
    DashboardTestResult result;
    result.m_gradeLevel = 8;
    result.m_indexScore = 65;
    result.m_clozeScore = 40;

    SECTION("Grade level")
        {
        result.m_testType = readability::readability_test_type::grade_level;
        CHECK(DashboardData::GetScore(result) == 8);
        result.m_testType = readability::readability_test_type::index_value_and_grade_level;
        CHECK(DashboardData::GetScore(result) == 8);
        result.m_testType =
            readability::readability_test_type::grade_level_and_predicted_cloze_score;
        CHECK(DashboardData::GetScore(result) == 8);
        }

    SECTION("Cloze score")
        {
        result.m_testType = readability::readability_test_type::predicted_cloze_score;
        CHECK(DashboardData::GetScore(result) == 40);
        }

    SECTION("Index score")
        {
        result.m_testType = readability::readability_test_type::index_value;
        CHECK(DashboardData::GetScore(result) == 65);
        }

    SECTION("Missing grade level does not fall back to another score")
        {
        result.m_testType = readability::readability_test_type::index_value_and_grade_level;
        result.m_gradeLevel = std::numeric_limits<double>::quiet_NaN();
        CHECK_FALSE(std::isfinite(DashboardData::GetScore(result)));
        result.m_testType =
            readability::readability_test_type::grade_level_and_predicted_cloze_score;
        CHECK_FALSE(std::isfinite(DashboardData::GetScore(result)));
        }
    }

TEST_CASE("Dashboard hardest documents", "[dashboard]")
    {
    SECTION("Higher grades are harder")
        {
        const auto hardest = DashboardData::SelectHardest(
            { MakeGrade(L"a", 6), MakeGrade(L"a", 12), MakeGrade(L"a", 9), MakeGrade(L"a", 3) }, 2);
        CHECK(hardest == std::vector<size_t>{ 1, 2 });
        }

    SECTION("Lower cloze scores are harder")
        {
        const auto hardest = DashboardData::SelectHardest(
            { MakeCloze(L"a", 50), MakeCloze(L"a", 20), MakeCloze(L"a", 35) }, 5);
        CHECK(hardest == std::vector<size_t>{ 1, 2, 0 });
        }

    SECTION("Lower Flesch scale scores are harder")
        {
        const auto hardest = DashboardData::SelectHardest(
            { MakeIndex(L"flesch-test", 70), MakeIndex(L"flesch-test", 40) }, 5);
        CHECK(hardest == std::vector<size_t>{ 1, 0 });
        }

    SECTION("Ties keep document order")
        {
        const auto hardest = DashboardData::SelectHardest(
            { MakeGrade(L"a", 8), MakeGrade(L"a", 10), MakeGrade(L"a", 10) }, 2);
        CHECK(hardest == std::vector<size_t>{ 1, 2 });
        }

    SECTION("Unrankable scores are skipped")
        {
        // invalid scores, and index scales of unknown direction
        CHECK(DashboardData::SelectHardest(
                  { MakeGrade(L"a", std::numeric_limits<double>::quiet_NaN()), MakeGrade(L"a", 7) },
                  5) == std::vector<size_t>{ 1 });
        CHECK(DashboardData::SelectHardest({ MakeIndex(L"a", 40), MakeIndex(L"a", 90) }, 5)
                  .empty());
        CHECK(DashboardData::SelectHardest({}, 5).empty());
        }
    }

TEST_CASE("Dashboard top key words from a list", "[dashboard]")
    {
    const std::vector<std::wstring> words{ L"cat", L"dog", L"fish", L"bird", L"frog" };
    const std::vector<size_t> frequencies{ 3, 9, 5, 5, 1 };
    size_t wordsRead{ 0 };
    const auto topWords = DashboardData::SelectTopKeyWords(
        words.size(), [&frequencies](const size_t row) { return frequencies[row]; },
        [&words, &wordsRead](const size_t row)
        {
            ++wordsRead;
            return words[row];
        },
        2);
    REQUIRE(topWords.size() == 3);
    CHECK(topWords[0].m_word == L"dog");
    CHECK(topWords[0].m_frequency == 9);
    CHECK(topWords[1].m_word == L"bird");
    CHECK(topWords[2].m_word == L"fish");
    // only the words that make the cut are read
    CHECK(wordsRead == 3);

    CHECK(DashboardData::SelectTopKeyWords(
              0, [](const size_t) { return size_t{ 0 }; },
              [](const size_t) { return std::wstring{}; }, 5)
              .empty());
    }

TEST_CASE("Dashboard top key words", "[dashboard]")
    {
    SECTION("Most frequent first")
        {
        const auto topWords = DashboardData::SelectTopKeyWords(
            { { L"cat", 3 }, { L"dog", 9 }, { L"bird", 5 }, { L"fish", 1 } }, 3);
        REQUIRE(topWords.size() == 3);
        CHECK(topWords[0].m_word == L"dog");
        CHECK(topWords[1].m_word == L"bird");
        CHECK(topWords[2].m_word == L"cat");
        }

    SECTION("Ties are sorted alphabetically")
        {
        const auto topWords = DashboardData::SelectTopKeyWords(
            { { L"dog", 4 }, { L"Cat", 4 }, { L"bird", 2 } }, 2);
        REQUIRE(topWords.size() == 2);
        CHECK(topWords[0].m_word == L"Cat");
        CHECK(topWords[1].m_word == L"dog");
        }

    SECTION("Words tied for the last place are all included")
        {
        const auto topWords = DashboardData::SelectTopKeyWords(
            { { L"cat", 5 }, { L"dog", 3 }, { L"bird", 3 }, { L"fish", 3 }, { L"frog", 1 } }, 2);
        REQUIRE(topWords.size() == 4);
        CHECK(topWords[0].m_word == L"cat");
        CHECK(topWords[1].m_word == L"bird");
        CHECK(topWords[2].m_word == L"dog");
        CHECK(topWords[3].m_word == L"fish");
        // everything ties
        CHECK(DashboardData::SelectTopKeyWords(
                  { { L"cat", 1 }, { L"dog", 1 }, { L"bird", 1 } }, 1).size() == 3);
        }

    SECTION("Nothing asked for")
        {
        CHECK(DashboardData::SelectTopKeyWords({ { L"cat", 1 } }, 0).empty());
        }

    SECTION("Fewer words than asked for")
        {
        CHECK(DashboardData::SelectTopKeyWords({ { L"cat", 1 } }, 5).size() == 1);
        CHECK(DashboardData::SelectTopKeyWords({}, 5).empty());
        }
    }

// NOLINTEND
// clang-format on
