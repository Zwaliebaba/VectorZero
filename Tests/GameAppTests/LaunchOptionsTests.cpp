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
    Assert::IsFalse(Held(parse.options).desk);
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

  TEST_METHOD(TheDeskIsRunOnlyWhenAskedFor)
  {
    // D138: --desk asks for the Ruler's Desk; --base is the default's old name and changes nothing.
    const std::vector<std::wstring> normal = {L"--run", L"review"};
    Assert::IsFalse(Held(ParseLaunchOptions(normal, {}).options).desk);
    const std::vector<std::wstring> base = {L"--base", L"--run", L"review"};
    Assert::IsFalse(Held(ParseLaunchOptions(base, {}).options).desk);
    const std::vector<std::wstring> desk = {L"--desk", L"--run", L"review"};
    Assert::IsTrue(Held(ParseLaunchOptions(desk, {}).options).desk);
    const std::vector<std::wstring> both = {L"--desk", L"--base", L"--run", L"review"};
    Assert::IsFalse(ParseLaunchOptions(both, {}).options.has_value());
  }

  TEST_METHOD(TheFirstWeekKeepsAFolderOfItsOwn)
  {
    // ADR-035, D138: the first week's run lives apart from the Ruler's Desk's unless --run names a
    // folder, and --base still finds it.
    const std::filesystem::path localAppData = LOCAL_APP_DATA;
    const std::vector<std::wstring> base = {L"--base"};
    Assert::IsTrue(Held(ParseLaunchOptions(base, localAppData).options).runFolder == GameApp::DefaultFirstWeekFolder(localAppData));
    const std::vector<std::wstring> desk = {L"--desk"};
    Assert::IsTrue(Held(ParseLaunchOptions(desk, localAppData).options).runFolder == GameApp::DefaultRunFolder(localAppData));
    Assert::IsFalse(GameApp::DefaultFirstWeekFolder(localAppData) == GameApp::DefaultRunFolder(localAppData));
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
