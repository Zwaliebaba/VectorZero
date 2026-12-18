#include "pch.h"

#include "GltfModel.h"
#include "ModelTable.h"
#include "TextureMips.h"

#include <algorithm>
#include <array>
#include <bit>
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
    // lamp's share, a window 55 per cent of it. A lamp's face is the panel's colour while it is off, and its own by the
    // lamp's share.
    const std::array<float, 3> material = {0.15f, 0.18f, 0.21f};
    const std::array<float, 3> light = {0.6f, 0.5f, 0.4f};
    const std::array<float, 3> lampColor = {0.66f, 0.45f, 0.17f};
    const std::array<float, 3> panelColor = {0.08f, 0.09f, 0.1f};
    for (std::uint32_t number = 0; number < 6; ++number)
    {
      for (const float lamp : {0.0f, 0.25f, 1.0f})
      {
        NeuronClient::MeshSurface surface;
        surface.material = material;
        surface.light = light;
        surface.lampColor = lampColor;
        surface.panelColor = panelColor;
        surface.materialNumber = number;
        surface.lamp = lamp;
        const std::array<float, 3> shown = NeuronClient::MeshSurfaceColor(surface);
        for (std::size_t channel = 0; channel < 3; ++channel)
        {
          float before = material[channel] * light[channel];
          if (number == 3)
          {
            before = (panelColor[channel] + (material[channel] - panelColor[channel]) * lamp) * light[channel];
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

  TEST_METHOD(ALampThatIsOffIsADarkLens)
  {
    // In full light an unlit lamp shows the panel's colour and nothing of its own, a lit one its own colour whatever
    // falls on it, and a recovering one lies between and is darker than the lit one.
    NeuronClient::MeshSurface surface;
    surface.material = {0.88f, 0.65f, 0.36f};
    surface.lampColor = surface.material;
    surface.panelColor = {0.08f, 0.09f, 0.1f};
    surface.light = {1.0f, 0.9f, 0.8f};
    surface.materialNumber = 3;
    const std::array<float, 3> off = NeuronClient::MeshSurfaceColor(surface);
    surface.lamp = 0.25f;
    const std::array<float, 3> recovering = NeuronClient::MeshSurfaceColor(surface);
    surface.lamp = 1.0f;
    const std::array<float, 3> lit = NeuronClient::MeshSurfaceColor(surface);
    for (std::size_t channel = 0; channel < 3; ++channel)
    {
      Assert::AreEqual(surface.panelColor[channel] * surface.light[channel], off[channel], L"off: the panel, lit");
      Assert::AreEqual(surface.lampColor[channel], lit[channel], 1e-6f, L"lit: its own colour");
      Assert::IsTrue(off[channel] < recovering[channel] && recovering[channel] < lit[channel], L"recovering lies between");
    }
  }

  TEST_METHOD(TheLitRoomsShowAboveTheScreensWhiteAndKeepTheirAmber)
  {
    // ADR-072, amended 18 December 2026. What is under the shoulder is as it was; above it the largest channel is bent
    // under 1 and the other two keep their share of it.
    const std::array<float, 3> sunlit = {0.6f, 0.55f, 0.47f};
    Assert::IsTrue(NeuronClient::MeshShouldered(sunlit) == sunlit, L"nothing sunlit is changed");
    const std::array<float, 3> amber = {2.64f, 1.956f, 1.089f};
    const std::array<float, 3> bent = NeuronClient::MeshShouldered(amber);
    Assert::IsTrue(bent[0] > 0.99f && bent[0] < 1.0f, L"under the screen's white");
    Assert::AreEqual(amber[1] / amber[0], bent[1] / bent[0], 1e-6f, L"the hue is kept");
    Assert::AreEqual(amber[2] / amber[0], bent[2] / bent[0], 1e-6f);
    // A lit window, glass in the dark: 55 per cent of the lamps' colour as built, three times that with the lit rooms,
    // which is at least 1.8 times as bright on the screen's scale and as amber.
    NeuronClient::MeshSurface glass;
    glass.lampColor = {0.88f, 0.652f, 0.363f};
    glass.panelColor = {0.077f, 0.086f, 0.099f};
    glass.materialNumber = 2;
    glass.lamp = 1.0f;
    const std::array<float, 3> built = NeuronClient::MeshSurfaceColor(glass);
    glass.litRooms = true;
    const std::array<float, 3> lit = NeuronClient::MeshSurfaceColor(glass);
    Assert::IsTrue(lit[0] >= 1.8f * built[0] && lit[0] < 1.0f, L"the level, under the shoulder");
    Assert::AreEqual(built[2] / built[0], lit[2] / lit[0], 1e-5f, L"as amber as it was");
    // A lamp's face: at the screen's ceiling when fully lit, and when it recovers no brighter than a twentieth more than
    // it was, so that the two states stay apart.
    NeuronClient::MeshSurface lamp = glass;
    lamp.material = lamp.lampColor;
    lamp.materialNumber = 3;
    Assert::IsTrue(NeuronClient::MeshSurfaceColor(lamp)[0] > 0.99f);
    lamp.lamp = 0.25f;
    const float recovering = NeuronClient::MeshSurfaceColor(lamp)[0];
    lamp.litRooms = false;
    Assert::IsTrue(recovering <= 1.15f * NeuronClient::MeshSurfaceColor(lamp)[0] && recovering < 0.3f);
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

  TEST_METHOD(Srgb8FromLinearIsTheFormulasByteAtEveryStep)
  {
    // ADR-081: the byte is found among thresholds halved out of the formula, not by a pow a texel. It is the formula's byte
    // on every float from 0 to 1 (checked so once, exhaustively, on Linux): here at every step's edge, 64 floats each
    // side of it, at a stride through the rest, and outside 0 to 1.
    const auto formula = [](float _linear)
    {
      const double linear = std::clamp(static_cast<double>(_linear), 0.0, 1.0);
      const double display = linear <= 0.0031308 ? linear * 12.92 : 1.055 * std::pow(linear, 1.0 / 2.4) - 0.055;
      return static_cast<std::uint8_t>(std::lround(std::clamp(display, 0.0, 1.0) * 255.0));
    };
    const auto check = [&](std::uint32_t _bits)
    {
      const float linear = std::bit_cast<float>(_bits);
      Assert::AreEqual(formula(linear), NeuronClient::Srgb8FromLinear(linear));
    };
    const std::uint32_t one = std::bit_cast<std::uint32_t>(1.0f);
    for (std::uint32_t step = 1; step < 256; ++step)
    {
      const double display = (static_cast<double>(step) - 0.5) / 255.0;
      const double edge = display <= 0.04045 ? display / 12.92 : std::pow((display + 0.055) / 1.055, 2.4);
      const std::uint32_t bits = std::bit_cast<std::uint32_t>(static_cast<float>(edge));
      for (std::uint32_t around = bits - 64; around <= bits + 64 && around <= one; ++around)
      {
        check(around);
      }
    }
    for (std::uint32_t bits = 0; bits <= one; bits += 4099)
    {
      check(bits);
    }
    for (const float outside : {-0.0f, -1.0e-30f, -0.5f, 1.0000001f, 2.0f, 1.0e30f})
    {
      Assert::AreEqual(formula(outside), NeuronClient::Srgb8FromLinear(outside));
    }
  }

  TEST_METHOD(TheTablesMipsAreTheChainsMakeMipsMakesForEachWayAnImageIsRead)
  {
    // ADR-081: the chains made before the textures, side by side, one for each image and way a slot reads it.
    NeuronClient::ModelTable table;
    for (std::uint32_t side : {8u, 4u})
    {
      NeuronClient::PngImage image;
      image.width = side;
      image.height = side / 2;
      image.rgba.resize(std::size_t{image.width} * image.height * 4);
      for (std::size_t at = 0; at < image.rgba.size(); ++at)
      {
        image.rgba[at] = static_cast<std::uint8_t>((at * 37 + side) % 256);
      }
      table.images.push_back(image);
    }
    NeuronClient::ModelPart part;
    part.looks[0].textures[static_cast<std::size_t>(NeuronClient::ModelSlot::BaseColor)] = NeuronClient::ModelTexture{.image = 0};
    part.looks[0].textures[static_cast<std::size_t>(NeuronClient::ModelSlot::Normal)] = NeuronClient::ModelTexture{.image = 0};
    part.looks[1].textures[static_cast<std::size_t>(NeuronClient::ModelSlot::Emission)] = NeuronClient::ModelTexture{.image = 1};
    table.parts.push_back(part);
    const NeuronClient::TableMips mips = NeuronClient::MakeTableMips(table);
    Assert::AreEqual(std::size_t{3}, mips.chains.size());
    for (const NeuronClient::TableMips::Chain& chain : mips.chains)
    {
      const std::vector<NeuronClient::PngImage> alone = NeuronClient::MakeMips(table.images[chain.image], chain.kind);
      Assert::AreEqual(alone.size(), chain.mips.size());
      for (std::size_t level = 0; level < alone.size(); ++level)
      {
        Assert::IsTrue(alone[level].width == chain.mips[level].width && alone[level].height == chain.mips[level].height &&
                       alone[level].rgba == chain.mips[level].rgba);
      }
    }
    Assert::IsTrue(mips.Find(0, NeuronClient::MipKind::Color) != nullptr && mips.Find(0, NeuronClient::MipKind::Normal) != nullptr &&
                   mips.Find(1, NeuronClient::MipKind::Color) != nullptr && mips.Find(1, NeuronClient::MipKind::Normal) == nullptr);
  }
};

} // namespace NeuronClientTests
