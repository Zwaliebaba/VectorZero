#include "pch.h"

#include "LaunchOptions.h"

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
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

  TEST_METHOD(TheStationsSpikeIsADeveloperViewAndOffByDefault)
  {
    // ADR-072: --station shows the spike's view in place of the game, only with --dev, and --station-msaa
    // draws it at four samples a pixel, only with --station. Neither is on unless asked for.
    const std::vector<std::wstring> normal = {L"--dev", L"--run", L"review"};
    Assert::IsFalse(Held(ParseLaunchOptions(normal, {}).options).station);
    Assert::IsFalse(Held(ParseLaunchOptions({}, LOCAL_APP_DATA).options).station);
    Assert::IsFalse(Held(ParseLaunchOptions({}, LOCAL_APP_DATA).options).stationMultisample);
    const std::vector<std::wstring> station = {L"--dev", L"--station", L"--run", L"review"};
    const GameApp::LaunchOptions plain = Held(ParseLaunchOptions(station, {}).options);
    Assert::IsTrue(plain.station && !plain.stationMultisample);
    const std::vector<std::wstring> smoothed = {L"--station-msaa", L"--station", L"--dev", L"--run", L"review"};
    const GameApp::LaunchOptions both = Held(ParseLaunchOptions(smoothed, {}).options);
    Assert::IsTrue(both.station && both.stationMultisample);
    const std::vector<std::wstring> noDev = {L"--station", L"--run", L"review"};
    Assert::IsFalse(ParseLaunchOptions(noDev, {}).options.has_value());
    const std::vector<std::wstring> noStation = {L"--dev", L"--station-msaa", L"--run", L"review"};
    Assert::IsFalse(ParseLaunchOptions(noStation, {}).options.has_value());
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
