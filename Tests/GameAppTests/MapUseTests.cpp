#include "pch.h"

#include "MapUse.h"
#include "RunLog.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

constexpr CommonLogic::SimDuration FIRST_WEEK = CommonLogic::RunStartSinceMonday(CommonLogic::SystemKind::Valen);

} // namespace

// D225: how each visit used the system map, in a file of its own beside Visits.csv, for G0's debrief
// question 4.
TEST_CLASS(MapUseTests)
{
public:
  TEST_METHOD(MapUseCsvHasItsPinnedHeader)
  {
    Assert::IsTrue(std::string(GameApp::MapUseHeader()) == "visit,start,map_seconds,cards_opened");
    Assert::IsTrue(GameApp::MAP_USE_FILE_NAME == L"MapUse.csv", L"Not Visits.csv, whose header stays pinned");
  }

  TEST_METHOD(AVisitCountsOnlyWhatFellWithinIt)
  {
    // The map shown from 10 s to 40 s and again from 70 s on, a card at 20 s and one at 90 s; a visit
    // from 30 s to 80 s holds 10 s of the first span and 10 of the second, and neither card. The next,
    // from 80 s to 100 s, holds the rest, and the card at 90 s, as the tab is still on screen.
    GameApp::MapUseTracker tracker;
    tracker.Frame(10'000, true, false);
    tracker.Frame(20'000, true, true);
    tracker.Frame(40'000, false, false);
    tracker.Frame(70'000, true, false);
    tracker.Frame(90'000, true, true);
    const GameApp::MapUse first = tracker.Take(30'000, 80'000);
    Assert::AreEqual(std::int64_t{20'000}, first.mapMilliseconds);
    Assert::AreEqual(std::uint32_t{0}, first.cardsOpened);
    const GameApp::MapUse second = tracker.Take(80'000, 100'000);
    Assert::AreEqual(std::int64_t{20'000}, second.mapMilliseconds, L"Counted from where the first visit ended, to this one's end");
    Assert::AreEqual(std::uint32_t{1}, second.cardsOpened);
    const GameApp::MapUse third = tracker.Take(100'000, 100'000);
    Assert::AreEqual(std::int64_t{0}, third.mapMilliseconds, L"Nothing is counted twice");
  }

  TEST_METHOD(EachVisitIsARowAfterTheHeader)
  {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroMapUseTest";
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    Assert::IsTrue(std::filesystem::create_directories(folder, error));
    const CommonLogic::SimTime first = CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Hours(2);
    const CommonLogic::SimTime second = first + CommonLogic::SimDuration::Hours(20);
    Assert::IsTrue(GameApp::AppendMapUse(folder, first, {93'250, 4}, FIRST_WEEK));
    Assert::IsTrue(GameApp::AppendMapUse(folder, second, {0, 0}, FIRST_WEEK));
    std::ifstream file(folder / GameApp::MAP_USE_FILE_NAME, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const std::string expected = std::string(GameApp::MapUseHeader()) + "\r\n" + "1," + CommonLogic::FormatRunTime(first, FIRST_WEEK) +
                                 ",93.250,4\r\n" + "2," + CommonLogic::FormatRunTime(second, FIRST_WEEK) + ",0.000,0\r\n";
    Assert::AreEqual(expected, text);
    file.close();
    std::filesystem::remove_all(folder, error);
  }
};

} // namespace GameAppTests
