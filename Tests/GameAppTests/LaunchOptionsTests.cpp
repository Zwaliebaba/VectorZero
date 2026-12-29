#include "pch.h"

#include "LaunchOptions.h"

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::LaunchParse;
using GameApp::ParseLaunchOptions;

namespace GameAppTests
{

namespace
{

/// The value a test expects to be there; a test that finds none fails here.
template <typename T> [[nodiscard]] const T& Held(const std::optional<T>& _value)
{
  if (!_value.has_value())
  {
    throw std::logic_error("A value was expected and there was none.");
  }
  return *_value;
}

constexpr const wchar_t* LOCAL_APP_DATA = L"C:\\Users\\Player\\AppData\\Local";

} // namespace

// MvpPlan 3.7 and 3.8: the run folder and --dev.
TEST_CLASS(LaunchOptionsTests)
{
public:
  TEST_METHOD(WithNoArgumentsTheRunLivesInLocalAppData)
  {
    // D138: the first week is the default launch, in a folder of its own.
    const LaunchParse parse = ParseLaunchOptions({}, LOCAL_APP_DATA);
    Assert::IsTrue(parse.options.has_value());
    Assert::AreEqual(std::wstring(L"C:\\Users\\Player\\AppData\\Local\\VectorZero\\FirstWeek"), Held(parse.options).runFolder.wstring());
    Assert::IsFalse(Held(parse.options).dev);
  }

  TEST_METHOD(RunNamesTheFolderAndDevOffersTheControls)
  {
    const std::vector<std::wstring> arguments = {L"--dev", L"--run", L"D:\\Shared\\Vector Zero"};
    const LaunchParse parse = ParseLaunchOptions(arguments, LOCAL_APP_DATA);
    Assert::IsTrue(parse.options.has_value());
    Assert::AreEqual(std::wstring(L"D:\\Shared\\Vector Zero"), Held(parse.options).runFolder.wstring());
    Assert::IsTrue(Held(parse.options).dev);
  }

  TEST_METHOD(RunNeedsNoLocalAppData)
  {
    const std::vector<std::wstring> arguments = {L"--run", L"E:\\Run"};
    const LaunchParse parse = ParseLaunchOptions(arguments, {});
    Assert::IsTrue(parse.options.has_value());
    Assert::AreEqual(std::wstring(L"E:\\Run"), Held(parse.options).runFolder.wstring());
  }

  TEST_METHOD(SoftwareRenderingIsExplicitAndRequiresDeveloperMode)
  {
    const std::vector<std::wstring> normal = {L"--dev", L"--run", L"review"};
    Assert::IsFalse(Held(ParseLaunchOptions(normal, {}).options).software);
    const std::vector<std::wstring> software = {L"--software", L"--run", L"review", L"--dev"};
    Assert::IsTrue(Held(ParseLaunchOptions(software, {}).options).software);
    const std::vector<std::wstring> refused = {L"--software", L"--run", L"review"};
    Assert::IsFalse(ParseLaunchOptions(refused, {}).options.has_value());
  }

  TEST_METHOD(TheFrameLogIsAskedForAndOffByDefault)
  {
    // A line a frame to the debugger only under --frame-log, which the application smoke test passes;
    // it needs no --dev.
    const std::vector<std::wstring> normal = {L"--dev", L"--run", L"review"};
    Assert::IsFalse(Held(ParseLaunchOptions(normal, {}).options).frameLog);
    Assert::IsFalse(Held(ParseLaunchOptions({}, LOCAL_APP_DATA).options).frameLog);
    const std::vector<std::wstring> smoke = {L"--dev", L"--software", L"--frame-log", L"--run", L"review"};
    const GameApp::LaunchOptions asked = Held(ParseLaunchOptions(smoke, {}).options);
    Assert::IsTrue(asked.frameLog);
    Assert::IsTrue(asked.dev && asked.software);
    const std::vector<std::wstring> alone = {L"--frame-log", L"--run", L"review"};
    Assert::IsTrue(Held(ParseLaunchOptions(alone, {}).options).frameLog);
  }

  TEST_METHOD(TheStationsLookIsOnAndOnlyADeveloperTurnsAPartOfItOff)
  {
    // D453, D454, D456, D457, D458: the lit rooms, the wear, the depth first, four samples, the ice's relief, the plating, the terrain
    // and every lamp are what a launch draws; a switch takes one away, to measure what it costs.
    const std::vector<std::wstring> normal = {L"--run", L"review"};
    const GameApp::LaunchOptions shipped = Held(ParseLaunchOptions(normal, {}).options);
    Assert::IsTrue(shipped.litRooms && shipped.wear && shipped.depthFirst && shipped.fourSamples && shipped.relief && shipped.plating &&
                   shipped.terrain);
    Assert::AreEqual(NeuronClient::MESH_LIGHTS_PER_PART, shipped.lampsPerPart);

    const std::vector<std::wstring> plain = {L"--no-lit-rooms", L"--no-wear",    L"--no-depth-first", L"--no-msaa", L"--no-relief",
                                             L"--no-plating",   L"--no-terrain", L"--lamps",          L"8",         L"--run",
                                             L"review",         L"--dev"};
    const GameApp::LaunchOptions measured = Held(ParseLaunchOptions(plain, {}).options);
    Assert::IsFalse(measured.litRooms || measured.wear || measured.depthFirst || measured.fourSamples || measured.relief ||
                    measured.plating || measured.terrain);
    Assert::AreEqual(8u, measured.lampsPerPart);

    for (const std::vector<std::wstring>& alone : {std::vector<std::wstring>{L"--no-lit-rooms"},
                                                   {L"--no-wear"},
                                                   {L"--no-depth-first"},
                                                   {L"--no-msaa"},
                                                   {L"--no-relief"},
                                                   {L"--no-plating"},
                                                   {L"--no-terrain"},
                                                   {L"--lamps", L"8"}})
    {
      std::vector<std::wstring> refused = normal;
      refused.insert(refused.end(), alone.begin(), alone.end());
      const LaunchParse parse = ParseLaunchOptions(refused, {});
      Assert::IsFalse(parse.options.has_value());
      Assert::IsTrue(parse.error.find(alone.front()) != std::wstring::npos);
      refused.emplace_back(L"--dev");
      Assert::IsTrue(ParseLaunchOptions(refused, {}).options.has_value());
    }
    for (const wchar_t* const most : {L"0", L"65", L"all", L""})
    {
      const std::vector<std::wstring> refused = {L"--dev", L"--run", L"review", L"--lamps", most};
      Assert::IsFalse(ParseLaunchOptions(refused, {}).options.has_value());
    }
  }

  TEST_METHOD(AwayMovesAResumedRunsClockOnOnlyForADeveloper)
  {
    // ADR-081: --away <days>, with --dev alone, from 1 to 365 days, for the smoke's measure of a resumed launch.
    Assert::AreEqual(0, Held(ParseLaunchOptions({}, LOCAL_APP_DATA).options).awayDays);
    const std::vector<std::wstring> week = {L"--dev", L"--away", L"7", L"--run", L"review"};
    Assert::AreEqual(7, Held(ParseLaunchOptions(week, {}).options).awayDays);
    const std::vector<std::wstring> year = {L"--away", L"365", L"--dev"};
    Assert::AreEqual(365, Held(ParseLaunchOptions(year, LOCAL_APP_DATA).options).awayDays);
    for (const std::vector<std::wstring>& wrong :
         {std::vector<std::wstring>{L"--away", L"7"}, std::vector<std::wstring>{L"--dev", L"--away"},
          std::vector<std::wstring>{L"--dev", L"--away", L"0"}, std::vector<std::wstring>{L"--dev", L"--away", L"366"},
          std::vector<std::wstring>{L"--dev", L"--away", L"-1"}, std::vector<std::wstring>{L"--dev", L"--away", L"1.5"},
          std::vector<std::wstring>{L"--dev", L"--away", L"1", L"--away", L"2"}})
    {
      const LaunchParse parse = ParseLaunchOptions(wrong, LOCAL_APP_DATA);
      Assert::IsFalse(parse.options.has_value());
      Assert::IsTrue(parse.error.find(L"--away") != std::wstring::npos);
    }
  }

  TEST_METHOD(TheLampsLightsAreMeasuredWhenAskedAndOnlyThen)
  {
    // ADR-078: --measure-lights runs the measure of the lamps' lights at launch, with --dev or without.
    Assert::IsFalse(Held(ParseLaunchOptions({}, LOCAL_APP_DATA).options).measureLights);
    const std::vector<std::wstring> asked = {L"--measure-lights", L"--run", L"review"};
    Assert::IsTrue(Held(ParseLaunchOptions(asked, {}).options).measureLights);
    const std::vector<std::wstring> developer = {L"--dev", L"--measure-lights"};
    Assert::IsTrue(Held(ParseLaunchOptions(developer, LOCAL_APP_DATA).options).measureLights);
  }

  TEST_METHOD(TheTexturesAreMeasuredFromTheFolderNamed)
  {
    // ADR-079: --measure-textures <folder> runs the measure on the textured parts in the folder, with --dev or without,
    // and never with --measure-lights.
    Assert::IsTrue(Held(ParseLaunchOptions({}, LOCAL_APP_DATA).options).measureTextures.empty());
    const std::vector<std::wstring> asked = {L"--measure-textures", L"textured", L"--run", L"review"};
    Assert::IsTrue(Held(ParseLaunchOptions(asked, {}).options).measureTextures == std::filesystem::path(L"textured"));
    for (const std::vector<std::wstring>& wrong : {std::vector<std::wstring>{L"--measure-textures"},
                                                   std::vector<std::wstring>{L"--measure-textures", L"a", L"--measure-textures", L"b"},
                                                   std::vector<std::wstring>{L"--measure-lights", L"--measure-textures", L"a"}})
    {
      const GameApp::LaunchParse parse = ParseLaunchOptions(wrong, LOCAL_APP_DATA);
      Assert::IsFalse(parse.options.has_value());
      Assert::IsTrue(parse.error.find(L"--measure-textures") != std::wstring::npos);
    }
  }

  TEST_METHOD(TheStationsBenchIsRetired)
  {
    // D308: --station opened the station's bench and --station-msaa drew it at four samples a pixel. The bench is gone,
    // the base screen is the station, and both are refused with the reason, with --dev or without.
    for (const std::wstring_view option : {std::wstring_view(L"--station"), std::wstring_view(L"--station-msaa")})
    {
      const std::vector<std::wstring> asked = {L"--dev", std::wstring(option), L"--run", L"review"};
      const GameApp::LaunchParse parse = ParseLaunchOptions(asked, {});
      Assert::IsFalse(parse.options.has_value());
      Assert::IsTrue(parse.error.find(L"D308") != std::wstring::npos);
    }
  }

  TEST_METHOD(TheDeskIsRetired)
  {
    // SA.9 (D117): --desk launched the Ruler's Desk, and is refused with the reason; --base is the
    // default's old name and changes nothing.
    const std::vector<std::wstring> base = {L"--base", L"--run", L"review"};
    Assert::IsTrue(ParseLaunchOptions(base, {}).options.has_value());
    const std::vector<std::wstring> desk = {L"--desk", L"--run", L"review"};
    const LaunchParse refused = ParseLaunchOptions(desk, {});
    Assert::IsFalse(refused.options.has_value());
    Assert::IsTrue(refused.error.find(L"SA.9") != std::wstring::npos);
  }

  TEST_METHOD(TheFirstWeekKeepsAFolderOfItsOwn)
  {
    // ADR-035, D138: the first week's run lives in a folder of its own unless --run names one, and
    // --base still finds it.
    const std::filesystem::path localAppData = LOCAL_APP_DATA;
    const std::vector<std::wstring> base = {L"--base"};
    Assert::IsTrue(Held(ParseLaunchOptions(base, localAppData).options).runFolder == GameApp::DefaultFirstWeekFolder(localAppData));
    const std::vector<std::wstring> named = {L"--base", L"--run", L"review"};
    Assert::IsTrue(Held(ParseLaunchOptions(named, localAppData).options).runFolder == std::filesystem::path(L"review"));
  }

  TEST_METHOD(WhatCannotBeReadIsRefused)
  {
    const std::vector<std::vector<std::wstring>> refused = {
      {L"--run"}, {L"--run", L""}, {L"--run", L"A", L"--run", L"B"}, {L"--deve"}, {L"Run"},
    };
    for (const std::vector<std::wstring>& arguments : refused)
    {
      const LaunchParse parse = ParseLaunchOptions(arguments, LOCAL_APP_DATA);
      Assert::IsFalse(parse.options.has_value());
      Assert::IsFalse(parse.error.empty());
    }
    const LaunchParse noFolder = ParseLaunchOptions({}, {});
    Assert::IsFalse(noFolder.options.has_value());
    Assert::IsFalse(noFolder.error.empty());
  }
};

} // namespace GameAppTests
