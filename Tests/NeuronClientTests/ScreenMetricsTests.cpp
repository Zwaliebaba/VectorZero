#include "pch.h"

#include "Edid.h"
#include "ScreenMetrics.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::EdidSize;
using NeuronClient::ScreenMetrics;

namespace NeuronClientTests
{

namespace
{

using EdidBlock = std::array<std::byte, 128>;

/// A base block with a valid header and checksum, a detailed timing descriptor of the given image
/// size in millimetres, and the given size in centimetres in the basic block.
[[nodiscard]] EdidBlock MakeEdid(unsigned _widthMillimeters, unsigned _heightMillimeters, unsigned _widthCentimeters,
                                 unsigned _heightCentimeters, bool _timing = true)
{
  EdidBlock edid = {};
  const std::array<unsigned, 8> header = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00};
  for (std::size_t index = 0; index < header.size(); ++index)
  {
    edid[index] = std::byte(header[index]);
  }
  edid[0x15] = std::byte(_widthCentimeters);
  edid[0x16] = std::byte(_heightCentimeters);
  if (_timing)
  {
    edid[0x36] = std::byte(0x6C); // a pixel clock: the slot holds a timing
    edid[0x37] = std::byte(0x8D);
  }
  edid[0x36 + 12] = std::byte(_widthMillimeters & 0xFFu);
  edid[0x36 + 13] = std::byte(_heightMillimeters & 0xFFu);
  edid[0x36 + 14] = std::byte(((_widthMillimeters >> 8u) << 4u) | (_heightMillimeters >> 8u));

  unsigned sum = 0;
  for (std::size_t index = 0; index < 127; ++index)
  {
    sum += std::to_integer<unsigned>(edid[index]);
  }
  edid[127] = std::byte((256 - sum % 256) % 256);
  return edid;
}

[[nodiscard]] bool Near(double _expected, double _actual)
{
  return std::abs(_expected - _actual) < 1e-3;
}

} // namespace

// ADR-008: millimetres are physical where the display says how big it is, and never smaller than
// Windows' scale makes them.
TEST_CLASS(ScreenMetricsTests)
{
public:
  TEST_METHOD(AnEdidGivesItsSizeInMillimeters)
  {
    const EdidBlock edid = MakeEdid(275, 183, 27, 18);
    const std::optional<EdidSize> size = NeuronClient::ParseEdidSize(edid);
    if (!size.has_value())
    {
      throw std::logic_error("A valid EDID was refused.");
    }
    Assert::AreEqual(275.0, static_cast<double>(size->widthMillimeters), 1e-6);
    Assert::AreEqual(183.0, static_cast<double>(size->heightMillimeters), 1e-6);
  }

  TEST_METHOD(ATelevisionNeedsTheHighBitsOfTheSize)
  {
    const std::optional<EdidSize> size = NeuronClient::ParseEdidSize(MakeEdid(1'209, 680, 121, 68));
    if (!size.has_value())
    {
      throw std::logic_error("A valid EDID was refused.");
    }
    Assert::AreEqual(1'209.0, static_cast<double>(size->widthMillimeters), 1e-6);
    Assert::AreEqual(680.0, static_cast<double>(size->heightMillimeters), 1e-6);
  }

  TEST_METHOD(WithoutATimingTheCentimetersAreUsed)
  {
    const std::optional<EdidSize> size = NeuronClient::ParseEdidSize(MakeEdid(0, 0, 34, 19, false));
    if (!size.has_value())
    {
      throw std::logic_error("A valid EDID was refused.");
    }
    Assert::AreEqual(340.0, static_cast<double>(size->widthMillimeters), 1e-6);
  }

  TEST_METHOD(DamagedOrSizelessEdidsGiveNothing)
  {
    EdidBlock damaged = MakeEdid(275, 183, 27, 18);
    damaged[20] = std::byte(0x42);
    Assert::IsFalse(NeuronClient::ParseEdidSize(damaged).has_value());

    EdidBlock notAnEdid = MakeEdid(275, 183, 27, 18);
    notAnEdid[1] = std::byte(0x00);
    Assert::IsFalse(NeuronClient::ParseEdidSize(notAnEdid).has_value());

    // A projector, and an aspect ratio written where the size belongs.
    Assert::IsFalse(NeuronClient::ParseEdidSize(MakeEdid(0, 0, 0, 0)).has_value());
    Assert::IsFalse(NeuronClient::ParseEdidSize(MakeEdid(16, 9, 0, 0)).has_value());

    const std::array<std::byte, 64> tooShort = {};
    Assert::IsFalse(NeuronClient::ParseEdidSize(tooShort).has_value());
  }

  TEST_METHOD(WithoutASizeTheScaleFactorDecides)
  {
    const ScreenMetrics metrics = NeuronClient::MetricsFor(std::nullopt, 1920, 1080, 1.5f);
    Assert::IsFalse(metrics.physicalSizeKnown);
    Assert::IsTrue(Near(1.5 * 96.0 / 25.4, metrics.pixelsPerMillimeter));
  }

  // A 13-inch Snapdragon X tablet: 2880 × 1920 on 275 × 183 mm, at Windows' default of 200%.
  TEST_METHOD(OnATabletAMillimeterIsAMillimeter)
  {
    const EdidSize tablet = {275.0f, 183.0f};
    const ScreenMetrics metrics = NeuronClient::MetricsFor(tablet, 2880, 1920, 2.0f);
    Assert::IsTrue(metrics.physicalSizeKnown);
    const double expected = std::hypot(2880.0, 1920.0) / std::hypot(275.0, 183.0);
    Assert::IsTrue(Near(expected, metrics.pixelsPerMillimeter));
    Assert::IsTrue(metrics.pixelsPerMillimeter > NeuronClient::NominalPixelsPerMillimeter(2.0f));

    // Turned on its side, nothing changes.
    Assert::IsTrue(Near(metrics.pixelsPerMillimeter, NeuronClient::MetricsFor(tablet, 1920, 2880, 2.0f).pixelsPerMillimeter));
  }

  TEST_METHOD(AScaleRaisedByThePlayerStillWins)
  {
    const ScreenMetrics metrics = NeuronClient::MetricsFor(EdidSize{275.0f, 183.0f}, 2880, 1920, 3.0f);
    Assert::IsTrue(metrics.physicalSizeKnown);
    Assert::IsTrue(Near(NeuronClient::NominalPixelsPerMillimeter(3.0f), metrics.pixelsPerMillimeter));
  }

  TEST_METHOD(AnImplausibleSizeIsNotBelieved)
  {
    const ScreenMetrics metrics = NeuronClient::MetricsFor(EdidSize{16.0f, 9.0f}, 1920, 1080, 1.0f);
    Assert::IsFalse(metrics.physicalSizeKnown);
    Assert::IsTrue(Near(96.0 / 25.4, metrics.pixelsPerMillimeter));
  }
};

} // namespace NeuronClientTests
