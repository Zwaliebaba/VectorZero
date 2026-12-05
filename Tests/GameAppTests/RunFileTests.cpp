#include "pch.h"

#include "RunFile.h"
#include "RunMarks.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "WallClock.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::RunFile;

namespace GameAppTests
{

namespace
{

constexpr std::int64_t ANCHOR_WALL_MILLISECONDS = 1'800'000'000'000;

// Magic and version, the universe's count, the anchor (wall, sim, speed) and the marks.
constexpr std::size_t FRAME_BYTES = 4 + 4 + 8 + 8 + 8 + 8 + 1 + 4;

/// A run file whose universe is 300 bytes that stand for any universe's save: the client only
/// carries them.
[[nodiscard]] RunFile MakeRunFile()
{
  RunFile file;
  for (int index = 0; index < 300; ++index)
  {
    file.universe.push_back(static_cast<std::byte>(index % 256));
  }
  file.anchor = GameApp::ClockAnchor(ANCHOR_WALL_MILLISECONDS, CommonLogic::SimTime::Milliseconds(86'400'000), 60);
  file.marks.counting = false;
  file.marks.delayScaleHundredths = 500;
  return file;
}

[[nodiscard]] const RunFile& Held(const std::optional<RunFile>& _file)
{
  if (!_file.has_value())
  {
    throw std::logic_error("A run file was expected and there was none.");
  }
  return *_file;
}

void AssertSame(const RunFile& _expected, const RunFile& _actual)
{
  Assert::IsTrue(_expected.universe == _actual.universe);
  Assert::AreEqual(_expected.anchor.SpeedFactor(), _actual.anchor.SpeedFactor());
  for (const std::int64_t later : {std::int64_t{0}, std::int64_t{1}, std::int64_t{3'600'000}})
  {
    Assert::AreEqual(_expected.anchor.SimAt(ANCHOR_WALL_MILLISECONDS + later).InMilliseconds(),
                     _actual.anchor.SimAt(ANCHOR_WALL_MILLISECONDS + later).InMilliseconds());
  }
  Assert::AreEqual(_expected.marks.counting, _actual.marks.counting);
  Assert::AreEqual(_expected.marks.delayScaleHundredths, _actual.marks.delayScaleHundredths);
}

/// Decodes _bytes, as a loader reading them from a file would.
[[nodiscard]] std::optional<RunFile> DecodeBytes(std::vector<std::byte> _bytes)
{
  auto archive = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  return RunFile::Decode(archive);
}

} // namespace

// MvpPlan 3.7 and ADR-006, run-file frame 1: the run's one file, the universe's save and the client's anchor.
TEST_CLASS(RunFileTests)
{
public:
  TEST_METHOD(ARunFileRoundTrips)
  {
    const RunFile original = MakeRunFile();
    auto written = original.Encode();
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    AssertSame(original, Held(RunFile::Decode(reader)));

    // Written again, it is the same bytes.
    Assert::IsTrue(Held(DecodeBytes(written.Bytes())).Encode().Bytes() == written.Bytes());
  }

  TEST_METHOD(TheLayoutIsTheFrameAroundTheUniverse)
  {
    const RunFile original = MakeRunFile();
    const std::vector<std::byte> bytes = original.Encode().Bytes();
    Assert::AreEqual(FRAME_BYTES + original.universe.size(), bytes.size());
    // "VZRF", then run-file frame 1, little-endian.
    const std::vector<std::byte> head = {std::byte{'V'}, std::byte{'Z'}, std::byte{'R'}, std::byte{'F'},
                                         std::byte{1},   std::byte{0},   std::byte{0},   std::byte{0}};
    Assert::IsTrue(std::vector<std::byte>(bytes.begin(), bytes.begin() + 8) == head);
    // The universe's bytes follow its count, unchanged.
    Assert::IsTrue(std::vector<std::byte>(bytes.begin() + 16, bytes.begin() + 16 + 300) == original.universe);
  }

  TEST_METHOD(AnEmptyUniverseRoundTrips)
  {
    RunFile original = MakeRunFile();
    original.universe.clear();
    AssertSame(original, Held(DecodeBytes(original.Encode().Bytes())));
  }

  TEST_METHOD(WhatIsNotAWholeRunFileIsRefused)
  {
    const std::vector<std::byte> good = MakeRunFile().Encode().Bytes();
    Assert::IsTrue(DecodeBytes(good).has_value());

    std::vector<std::byte> wrongMagic = good;
    wrongMagic[0] = std::byte{'X'};
    Assert::IsFalse(DecodeBytes(wrongMagic).has_value());

    // Another frame is refused, and so is a bare universe's save, which begins "VZSV".
    std::vector<std::byte> otherFrame = good;
    otherFrame[4] = std::byte{2};
    Assert::IsFalse(DecodeBytes(otherFrame).has_value());
    std::vector<std::byte> bareUniverse = good;
    bareUniverse[2] = std::byte{'S'};
    bareUniverse[3] = std::byte{'V'};
    Assert::IsFalse(DecodeBytes(bareUniverse).has_value());

    std::vector<std::byte> shortByOne = good;
    shortByOne.pop_back();
    Assert::IsFalse(DecodeBytes(shortByOne).has_value());

    std::vector<std::byte> oneOver = good;
    oneOver.push_back(std::byte{0});
    Assert::IsFalse(DecodeBytes(oneOver).has_value());

    // A count of universe bytes larger than the file.
    std::vector<std::byte> hugeCount = good;
    hugeCount[15] = std::byte{0x7F};
    Assert::IsFalse(DecodeBytes(hugeCount).has_value());

    // A speed of 0, then a negative delay scale.
    std::vector<std::byte> stopped = good;
    for (std::size_t index = good.size() - 13; index < good.size() - 5; ++index)
    {
      stopped[index] = std::byte{0};
    }
    Assert::IsFalse(DecodeBytes(stopped).has_value());
    std::vector<std::byte> negativeScale = good;
    negativeScale.back() = std::byte{0xFF};
    Assert::IsFalse(DecodeBytes(negativeScale).has_value());

    Assert::IsFalse(DecodeBytes({}).has_value());
    auto writer = NeuronCore::SaveArchive::ForWriting();
    Assert::IsFalse(RunFile::Decode(writer).has_value(), L"an archive being written is not read");
  }

  TEST_METHOD(AFileIsWrittenAndReadInTheRunFolder)
  {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroRunFileTests";
    std::filesystem::create_directories(folder);
    const std::filesystem::path path = RunFile::PathIn(folder);
    Assert::AreEqual(std::wstring(L"Run.sav"), path.filename().wstring());

    RunFile first = MakeRunFile();
    first.marks.counting = true;
    Assert::IsTrue(first.WriteTo(path));
    const RunFile second = MakeRunFile();
    Assert::IsTrue(second.WriteTo(path));
    AssertSame(second, Held(RunFile::ReadFrom(path)));

    std::filesystem::remove_all(folder);
    Assert::IsFalse(RunFile::ReadFrom(path).has_value(), L"no file reads as no run");
  }
};

} // namespace GameAppTests
