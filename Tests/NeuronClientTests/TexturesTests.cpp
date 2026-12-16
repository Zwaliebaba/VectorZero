#include "pch.h"

#include "GltfModel.h"
#include "ModelTable.h"
#include "TextureMips.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::ModelVertex;

namespace NeuronClientTests
{

namespace
{

/// A unit quad in the plane z = 0 facing +Z, its corners' coordinates as _uvs gives them, two triangles counter-clockwise.
[[nodiscard]] std::vector<ModelVertex> Quad(const std::array<std::array<float, 2>, 4>& _uvs)
{
  constexpr std::array<std::array<float, 3>, 4> CORNERS = {
    {{0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}}};
  std::vector<ModelVertex> vertices;
  vertices.reserve(CORNERS.size());
  for (std::size_t at = 0; at < CORNERS.size(); ++at)
  {
    vertices.push_back({CORNERS[at], {0.0f, 0.0f, 1.0f}, 0, _uvs[at], {0.0f, 0.0f, 0.0f, 0.0f}});
  }
  return vertices;
}

constexpr std::array<std::uint32_t, 6> QUAD_INDICES = {0, 1, 2, 0, 2, 3};

void ExpectTangent(const ModelVertex& _vertex, const std::array<float, 4>& _expected)
{
  for (std::size_t axis = 0; axis < 4; ++axis)
  {
    Assert::AreEqual(_expected[axis], _vertex.tangent[axis], 1e-6f);
  }
}

} // namespace

// ADR-079: a part's images made ready to draw, and the rule a face takes its colour by, without a GPU.
TEST_CLASS(TexturesTests)
{
public:
  TEST_METHOD(TangentsAreMadeAsMikkTSpaceAndBlenderMakeThemOnAKnownQuad)
  {
    // glTF's v runs down the image: a quad mapped as Blender lays an image on it, u along +X and the image's top at +Y, has
    // its tangent along +X and its bitangent, up the image, along +Y = cross(normal, tangent): a sign of +1.
    std::vector<ModelVertex> laid = Quad({{{0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}}});
    NeuronClient::MakeTangents(laid, QUAD_INDICES);
    for (const ModelVertex& vertex : laid)
    {
      ExpectTangent(vertex, {1.0f, 0.0f, 0.0f, 1.0f});
    }
    // The image mirrored across: u falls along +X, so the tangent is -X, and the bitangent's sign turns.
    std::vector<ModelVertex> mirrored = Quad({{{1.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.0f}, {1.0f, 0.0f}}});
    NeuronClient::MakeTangents(mirrored, QUAD_INDICES);
    ExpectTangent(mirrored[2], {-1.0f, 0.0f, 0.0f, -1.0f});
    // The image turned a quarter: u grows along +Y.
    std::vector<ModelVertex> turned = Quad({{{0.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}}});
    NeuronClient::MakeTangents(turned, QUAD_INDICES);
    ExpectTangent(turned[0], {0.0f, 1.0f, 0.0f, 1.0f});
    // A tangent the file gave, its fourth not 0, is kept.
    std::vector<ModelVertex> given = Quad({{{0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}}});
    for (ModelVertex& vertex : given)
    {
      vertex.tangent = {0.0f, 1.0f, 0.0f, -1.0f};
    }
    NeuronClient::MakeTangents(given, QUAD_INDICES);
    ExpectTangent(given[1], {0.0f, 1.0f, 0.0f, -1.0f});
  }

  TEST_METHOD(ColorMipsAreAveragedInLightAndNormalMipsMadeUnit)
  {
    // Black and white in a 2 x 2 checker: half the light, which sRGB shows as 188, not 128.
    NeuronClient::PngImage checker;
    checker.width = 2;
    checker.height = 2;
    checker.rgba = {0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 0, 0, 0, 0, 0};
    const std::vector<NeuronClient::PngImage> color = NeuronClient::MakeMips(checker, NeuronClient::MipKind::Color);
    Assert::AreEqual(std::size_t{1}, color.size());
    Assert::AreEqual(1u, color[0].width);
    Assert::AreEqual(std::uint8_t{188}, color[0].rgba[0]);
    Assert::AreEqual(std::uint8_t{128}, color[0].rgba[3], L"alpha is averaged as it is");
    // Two normals tilted each way along X average to straight out, unit again; a 5 x 3 image takes three levels.
    NeuronClient::PngImage normals;
    normals.width = 2;
    normals.height = 1;
    normals.rgba = {218, 128, 218, 255, 37, 128, 218, 255};
    const std::vector<NeuronClient::PngImage> flat = NeuronClient::MakeMips(normals, NeuronClient::MipKind::Normal);
    Assert::AreEqual(std::uint8_t{128}, flat[0].rgba[0]);
    Assert::AreEqual(std::uint8_t{128}, flat[0].rgba[1]);
    Assert::AreEqual(std::uint8_t{255}, flat[0].rgba[2], L"made unit: straight out");
    NeuronClient::PngImage odd;
    odd.width = 5;
    odd.height = 3;
    odd.rgba.assign(std::size_t{5} * 3 * 4, 200);
    const std::vector<NeuronClient::PngImage> levels = NeuronClient::MakeMips(odd, NeuronClient::MipKind::Color);
    Assert::AreEqual(std::size_t{2}, levels.size());
    Assert::IsTrue(levels[0].width == 2 && levels[0].height == 1 && levels[1].width == 1 && levels[1].height == 1);
    Assert::AreEqual(std::uint8_t{200}, levels[1].rgba[0], L"an even colour stays");
  }

  TEST_METHOD(AFaceWithNoImageShowsTheColorItShowedBeforeImages)
  {
    // The rule before C-31, for every material and lamp share: the material's colour lit, a lamp its own colour by the
    // lamp's share, a window 55 per cent of it.
    const std::array<float, 3> material = {0.15f, 0.18f, 0.21f};
    const std::array<float, 3> light = {0.6f, 0.5f, 0.4f};
    const std::array<float, 3> lampColor = {0.66f, 0.45f, 0.17f};
    for (std::uint32_t number = 0; number < 6; ++number)
    {
      for (const float lamp : {0.0f, 0.25f, 1.0f})
      {
        NeuronClient::MeshSurface surface;
        surface.material = material;
        surface.light = light;
        surface.lampColor = lampColor;
        surface.materialNumber = number;
        surface.lamp = lamp;
        const std::array<float, 3> shown = NeuronClient::MeshSurfaceColor(surface);
        for (std::size_t channel = 0; channel < 3; ++channel)
        {
          float before = material[channel] * light[channel];
          if (number == 3)
          {
            before = before + (lampColor[channel] - before) * lamp;
          }
          else if (number == 2)
          {
            before = before + (lampColor[channel] * 0.55f - before) * lamp;
          }
          Assert::AreEqual(before, shown[channel], L"bit for bit");
        }
      }
    }
    // The neutral defaults a part with no image binds give the same: white multiplies by 1, black adds 0.
    NeuronClient::MeshSurface neutral;
    neutral.material = material;
    neutral.light = light;
    neutral.baseTexel = std::array<float, 3>{1.0f, 1.0f, 1.0f};
    neutral.emissionTexel = std::array<float, 3>{0.0f, 0.0f, 0.0f};
    neutral.lamp = 1.0f;
    NeuronClient::MeshSurface none = neutral;
    none.baseTexel.reset();
    none.emissionTexel.reset();
    Assert::IsTrue(NeuronClient::MeshSurfaceColor(neutral) == NeuronClient::MeshSurfaceColor(none));
    Assert::AreEqual(1.0f, NeuronClient::LinearFromSrgb8(255), L"white decodes to exactly 1");
    Assert::AreEqual(0.0f, NeuronClient::LinearFromSrgb8(0));
  }

  TEST_METHOD(TheBaseImageMultipliesTheFactorAndTheEmissionGoesWithTheLamps)
  {
    NeuronClient::MeshSurface surface;
    surface.material = {0.5f, 0.4f, 0.2f};
    surface.light = {1.0f, 1.0f, 1.0f};
    surface.baseTexel = std::array<float, 3>{0.5f, 1.0f, 0.25f};
    Assert::IsTrue(NeuronClient::MeshSurfaceColor(surface) == std::array<float, 3>{0.25f, 0.4f, 0.05f}, L"texture x factor");
    // A window painted on the hull: its emission times its factor times the lamp's share, dark at 0 and a quarter at
    // the recovery's share, added to what the face shows.
    surface.baseTexel.reset();
    surface.light = {0.0f, 0.0f, 0.0f};
    surface.emissionTexel = std::array<float, 3>{1.0f, 0.5f, 0.0f};
    surface.emissionFactor = {0.8f, 0.8f, 0.8f};
    for (const float lamp : {0.0f, 0.25f, 1.0f})
    {
      surface.lamp = lamp;
      const std::array<float, 3> shown = NeuronClient::MeshSurfaceColor(surface);
      Assert::AreEqual(0.8f * lamp, shown[0], 1e-6f);
      Assert::AreEqual(0.4f * lamp, shown[1], 1e-6f);
      Assert::AreEqual(0.0f, shown[2]);
    }
  }
};

} // namespace NeuronClientTests
