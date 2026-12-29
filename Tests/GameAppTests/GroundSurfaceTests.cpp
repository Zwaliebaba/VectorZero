#include "pch.h"

#include "BaseModel.h"
#include "DrawList.h"
#include "Geometry.h"
#include "GroundSurface.h"
#include "OutpostState.h"
#include "Random.h"
#include "TerrainView.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::GroundAim;
using GameApp::GroundField;

namespace GameAppTests
{

namespace
{

/// The ground's area on one screen, and its pixels to a millimetre.
struct GroundScreen
{
  NeuronClient::Rect area;
  NeuronClient::Rect room; // the fields' own, as GroundSheet gives it
  float pixelsPerMillimeter = 1.0f;
};
constexpr GroundScreen PHONE = {{0.0f, 244.0f, 780.0f, 1608.0f}, {0.0f, 412.0f, 780.0f, 1090.0f}, 11.1f};
constexpr GroundScreen TABLET = {{0.0f, 112.0f, 2560.0f, 1640.0f}, {0.0f, 372.0f, 1850.0f, 1640.0f}, 9.34f};

/// Fields laid out as D391 lays them: evenly over the disc, no two nearer than their least spacing.
[[nodiscard]] std::vector<GroundField> FieldsOf(std::uint64_t _seed)
{
  NeuronCore::Random random(_seed, 1);
  std::vector<GroundField> fields;
  for (std::int32_t draw = 0; draw < 4'000 && fields.size() < static_cast<std::size_t>(CommonLogic::GROUND_FIELDS); ++draw)
  {
    const auto along = [&random] { return static_cast<std::int32_t>(random.Below(2'001)) - 1'000; };
    GroundField field;
    field.index = static_cast<std::int32_t>(fields.size());
    field.place.x = along();
    field.place.y = along();
    if (CommonLogic::FieldDistance({}, field.place) <= 1'000 &&
        std::ranges::all_of(fields,
                            [&field](const GroundField& _other) {
                              return CommonLogic::FieldDistance(_other.place, field.place) >= CommonLogic::GROUND_FIELD_SPACING_THOUSANDTHS;
                            }))
    {
      fields.push_back(field);
    }
  }
  return fields;
}

/// The least millimetres between two fields' middles over many grounds on _screen.
[[nodiscard]] float LeastMillimeters(const GroundScreen& _screen)
{
  float least = std::numeric_limits<float>::max();
  for (std::uint64_t seed = 0; seed < 400; ++seed)
  {
    const std::vector<GroundField> fields = FieldsOf(seed);
    const GroundAim aim = GameApp::AimGround(_screen.area, _screen.room, fields, 1);
    for (std::size_t one = 0; one < fields.size(); ++one)
    {
      const NeuronClient::Point from = aim.FieldBox(GameApp::GroundPlace(fields[one].place)).Center();
      for (std::size_t other = one + 1; other < fields.size(); ++other)
      {
        const NeuronClient::Point to = aim.FieldBox(GameApp::GroundPlace(fields[other].place)).Center();
        least = std::min(least, std::hypot(to.x - from.x, to.y - from.y) / _screen.pixelsPerMillimeter);
      }
    }
  }
  return least;
}

} // namespace

/// The ground on its slant (ADR-102).
TEST_CLASS(GroundSurfaceTests)
{
public:
  TEST_METHOD(FieldsKeepAFingersWidthApartOnEveryGround)
  {
    // 9 mm is the least a finger needs (Architecture.md section 6).
    for (const GroundScreen& screen : {PHONE, TABLET})
    {
      const float least = LeastMillimeters(screen);
      Logger::WriteMessage(std::format("{:.2f} mm\n", least).c_str());
      Assert::IsTrue(least >= 9.0f);
    }
  }
};

} // namespace GameAppTests
