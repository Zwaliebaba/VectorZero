#include "pch.h"

#include "StationTags.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::StationTag;
using GameApp::StationTagPlace;
using GameApp::TagObstacle;
using NeuronClient::Rect;

namespace GameAppTests
{

namespace
{

constexpr Rect REGION = {100.0f, 50.0f, 1'100.0f, 850.0f};
constexpr float GAP = 12.0f;
constexpr float LEAST = 40.0f;

[[nodiscard]] bool Apart(const Rect& _a, const Rect& _b, float _gap) noexcept
{
  return _a.right + _gap <= _b.left || _b.right + _gap <= _a.left || _a.bottom + _gap <= _b.top || _b.bottom + _gap <= _a.top;
}

/// Ten tags along a spire that leans from the lower left to the upper right of REGION, as the station's modules stand.
[[nodiscard]] std::vector<StationTag> SpireTags()
{
  std::vector<StationTag> tags;
  for (std::size_t at = 0; at < 10; ++at)
  {
    const float along = static_cast<float>(at) / 9.0f;
    tags.push_back({{400.0f + 400.0f * along, 700.0f - 500.0f * along}, {at % 2 == 0 ? 170.0f : 130.0f, 50.0f}});
  }
  return tags;
}

} // namespace

// Where the leaning view's tags stand (D455).
TEST_CLASS(StationTagsTests)
{
public:
  TEST_METHOD(TagsStandWholeInTheirRegionAndApart)
  {
    const std::vector<StationTag> tags = SpireTags();
    const std::vector<StationTagPlace> places = GameApp::PlaceStationTags(tags, REGION, {}, GAP, LEAST);
    Assert::AreEqual(tags.size(), places.size());
    for (std::size_t at = 0; at < places.size(); ++at)
    {
      const Rect& plate = places[at].plate;
      Assert::AreEqual(tags[at].size.width, plate.Width(), 0.01f);
      Assert::AreEqual(tags[at].size.height, plate.Height(), 0.01f);
      Assert::IsTrue(plate.left >= REGION.left && plate.top >= REGION.top && plate.right <= REGION.right && plate.bottom <= REGION.bottom);
      Assert::IsFalse(plate.Contains(tags[at].target), L"Off what it names");
      // Its leader leaves the middle of the side its target is on.
      Assert::AreEqual(plate.Center().y, places[at].end.y, 0.01f);
      Assert::AreEqual(tags[at].target.x < plate.Center().x ? plate.left : plate.right, places[at].end.x, 0.01f);
      for (std::size_t other = at + 1; other < places.size(); ++other)
      {
        Assert::IsTrue(Apart(plate, places[other].plate, GAP - 0.01f), L"No two tags touch");
      }
    }
  }

  TEST_METHOD(TheSameTagsStandInTheSamePlaces)
  {
    const std::vector<StationTag> tags = SpireTags();
    const std::vector<StationTagPlace> first = GameApp::PlaceStationTags(tags, REGION, {}, GAP, LEAST);
    const std::vector<StationTagPlace> second = GameApp::PlaceStationTags(tags, REGION, {}, GAP, LEAST);
    for (std::size_t at = 0; at < tags.size(); ++at)
    {
      Assert::AreEqual(first[at].plate.left, second[at].plate.left);
      Assert::AreEqual(first[at].plate.top, second[at].plate.top);
    }
  }

  TEST_METHOD(ATagKeepsOffWhatItWouldHideWhereThereIsRoom)
  {
    const std::array<StationTag, 1> tag = {{{{600.0f, 450.0f}, {160.0f, 50.0f}}}};
    const std::array<TagObstacle, 1> body = {{{{600.0f, 450.0f}, 120.0f, 400.0f}}};
    const Rect plate = GameApp::PlaceStationTags(tag, REGION, body, GAP, LEAST).at(0).plate;
    const float across = std::max({plate.left - 600.0f, 0.0f, 600.0f - plate.right});
    const float down = std::max({plate.top - 450.0f, 0.0f, 450.0f - plate.bottom});
    Assert::IsTrue(std::hypot(across, down) >= 119.0f, L"Clear of the round");
    Assert::IsTrue(std::hypot(across, down) < 200.0f, L"And still close to it");
  }

  TEST_METHOD(NoTagsAreNoPlaces)
  {
    Assert::IsTrue(GameApp::PlaceStationTags({}, REGION, {}, GAP, LEAST).empty());
  }
};

} // namespace GameAppTests
