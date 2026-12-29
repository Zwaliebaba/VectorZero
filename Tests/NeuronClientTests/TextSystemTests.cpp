#include "pch.h"

#include "TextSystem.h"

#include <cmath>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronClientTests
{

TEST_CLASS(TextSystemTests)
{
public:
  TEST_METHOD(UnboundedMeasurementKeepsTheBrandAndClockVisible)
  {
    NeuronClient::TextSystem text;
    Assert::IsTrue(text.Create());
    NeuronClient::TextStyle style;
    style.emPixels = 22.0f;
    style.singleLine = true;
    for (const auto* label : {L"Vector:Zero", L"Wed 12:07 · Aboard the court ship"})
    {
      const auto bounded = text.Measure(label, style, 1000.0f);
      text.NextFrame();
      const auto unbounded = text.Measure(label, style, 1.0e9f);
      Assert::IsTrue(unbounded.width > 0.0f && std::isfinite(unbounded.width));
      Assert::AreEqual(bounded.width, unbounded.width, 0.1f);
      Assert::AreEqual(bounded.height, unbounded.height, 0.1f);
    }
  }

  TEST_METHOD(SingleLineLabelsNeverWrapAtTheirMeasuredWidth)
  {
    NeuronClient::TextSystem text;
    Assert::IsTrue(text.Create());
    for (const float em : {14.0f, 22.0f, 33.0f, 44.0f})
    {
      NeuronClient::TextStyle style;
      style.emPixels = em;
      style.weight = NeuronClient::FontWeight::Bold;
      style.singleLine = true;
      const auto measured = text.Measure(L"Quiet", style, 1000.0f);
      const auto exact = text.Measure(L"Quiet", style, measured.width);
      const auto narrow = text.Measure(L"Quiet", style, measured.width * 0.5f);
      Assert::AreEqual(measured.height, exact.height, 0.1f);
      Assert::AreEqual(measured.height, narrow.height, 0.1f);

      NeuronClient::DrawList draw;
      draw.Text(L"Quiet", style, {0, 0, measured.width, measured.height}, {1, 1, 1, 1});
      std::vector<NeuronClient::GlyphInstance> glyphs;
      std::vector<std::size_t> first;
      text.Build(draw.Texts(), glyphs, first);
      Assert::IsTrue(!glyphs.empty());
    }
  }

  TEST_METHOD(TrackingAddsItsRoomAfterEachLetter)
  {
    // D459: a heading's capitals stand apart by a share of an em, and the measure counts it, so that nothing beside
    // them is overrun. The style is part of the layout's key, so the plain text keeps its own width.
    NeuronClient::TextSystem text;
    Assert::IsTrue(text.Create());
    NeuronClient::TextStyle plain;
    plain.emPixels = 20.0f;
    plain.singleLine = true;
    NeuronClient::TextStyle tracked = plain;
    tracked.trackingEms = 0.1f;
    const float before = text.Measure(L"CRADLE", plain, 1000.0f).width;
    const float after = text.Measure(L"CRADLE", tracked, 1000.0f).width;
    Assert::AreEqual(before + 6 * 0.1f * 20.0f, after, 0.6f, L"Six letters, two pixels each");
    Assert::AreEqual(before, text.Measure(L"CRADLE", plain, 1000.0f).width, 0.01f);
  }
};

} // namespace NeuronClientTests
