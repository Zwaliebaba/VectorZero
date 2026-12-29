#include "pch.h"

#include "AtlasPacker.h"
#include "DrawList.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::BatchKind;
using NeuronClient::Color;

namespace NeuronClientTests
{

// MvpPlan S2.1 and S2.2: what the pipelines are given.
TEST_CLASS(DrawListTests)
{
public:
  TEST_METHOD(ShapesAndTextKeepTheirOrderInBatches)
  {
    NeuronClient::DrawList draw;
    const Color white = {1, 1, 1, 1};
    draw.FillRect({0, 0, 10, 10}, white);
    draw.FillCircle({5, 5}, 3, white);
    draw.Text(L"one", {}, {0, 0, 100, 20}, white);
    draw.Text(L"two", {}, {0, 20, 100, 40}, white);
    draw.Line({0, 0}, {10, 10}, 1, white);

    const std::vector<NeuronClient::Batch>& batches = draw.Batches();
    Assert::AreEqual(std::size_t{3}, batches.size());
    Assert::IsTrue(batches[0].kind == BatchKind::Shapes && batches[0].first == 0 && batches[0].count == 2);
    Assert::IsTrue(batches[1].kind == BatchKind::Text && batches[1].first == 0 && batches[1].count == 2);
    Assert::IsTrue(batches[2].kind == BatchKind::Shapes && batches[2].first == 2 && batches[2].count == 1);
  }

  TEST_METHOD(ASurfaceIsABatchOfItsOwnForThePlanetsPipeline)
  {
    // D181, ADR-041: a procedural surface is a shape instance in a batch the planets pipeline draws,
    // with its palette and seed packed in the radius and the light's side in its kind.
    NeuronClient::DrawList draw;
    const Color white = {1, 1, 1, 1};
    draw.FillCircle({5, 5}, 3, white);
    draw.FillSurface({50, 50}, 40, NeuronClient::SurfacePalette::Rust, 4097u, white, -0.5f, 0.4f, 0.7f);
    draw.FillSurface({150, 50}, 40, NeuronClient::SurfacePalette::Ice, 12u, white, 0.0f, 0.0f, -1.0f);
    draw.FillCircle({5, 5}, 3, white);

    const std::vector<NeuronClient::Batch>& batches = draw.Batches();
    Assert::AreEqual(std::size_t{3}, batches.size());
    Assert::IsTrue(batches[0].kind == BatchKind::Shapes && batches[0].count == 1);
    Assert::IsTrue(batches[1].kind == BatchKind::Surfaces && batches[1].first == 1 && batches[1].count == 2);
    Assert::IsTrue(batches[2].kind == BatchKind::Shapes && batches[2].first == 3);
    const NeuronClient::ShapeInstance& rust = draw.Shapes()[1];
    Assert::IsTrue(rust.kind == NeuronClient::ShapeKind::SurfaceFront);
    Assert::AreEqual(static_cast<float>(1u * NeuronClient::SURFACE_SEED_SPAN + 1u), rust.radius, L"The seed wraps at the span");
    Assert::IsTrue(draw.Shapes()[2].kind == NeuronClient::ShapeKind::SurfaceBehind);

    NeuronClient::DrawList copy;
    copy.Append(draw);
    Assert::IsTrue(copy.Batches().size() == 3 && copy.Batches()[1].kind == BatchKind::Surfaces);
  }

  TEST_METHOD(TheStarIsAPhotosphereAndAnAddedCoronaEachInABatchOfItsOwn)
  {
    // D189, ADR-043: the photosphere is drawn by the stars pipeline and the corona by its additive
    // twin, each from the shapes' instances; the time into the star's period rides in the thickness.
    NeuronClient::DrawList draw;
    const Color white = {1, 1, 1, 1};
    draw.FillCircle({5, 5}, 3, white);
    draw.FillPhotosphere({100, 100}, 30, white, NeuronClient::STAR_PERIOD_SECONDS * 2.0 + 12.5);
    draw.AddCorona({100, 100}, 30, 90, white, 1.5f, -1.0);
    draw.AddCorona({100, 100}, 30, 20, white, 1.0f, 0.0);
    draw.AddCorona({100, 100}, 30, 90, white, 0.0f, 0.0);
    draw.Text(L"VALEN", {}, {140, 90, 240, 110}, white);

    const std::vector<NeuronClient::Batch>& batches = draw.Batches();
    Assert::AreEqual(std::size_t{4}, batches.size(), L"A corona inside its disc, or of no strength, is dropped");
    Assert::IsTrue(batches[1].kind == BatchKind::Stars && batches[1].first == 1 && batches[1].count == 1);
    Assert::IsTrue(batches[2].kind == BatchKind::Coronas && batches[2].first == 2 && batches[2].count == 1);
    Assert::IsTrue(batches[3].kind == BatchKind::Text);

    const NeuronClient::ShapeInstance& photosphere = draw.Shapes()[1];
    Assert::IsTrue(photosphere.kind == NeuronClient::ShapeKind::Photosphere);
    Assert::AreEqual(70.0f, photosphere.x0, 1e-6f);
    Assert::AreEqual(12.5f, photosphere.thickness, 1e-4f, L"The time wraps at the period");
    const NeuronClient::ShapeInstance& corona = draw.Shapes()[2];
    Assert::IsTrue(corona.kind == NeuronClient::ShapeKind::Corona);
    Assert::AreEqual(10.0f, corona.x0, 1e-6f, L"The corona's quad is its reach");
    Assert::AreEqual(30.0f, corona.radius, 1e-6f, L"and its radius the disc's");
    Assert::AreEqual(1.0f, corona.padding, 1e-6f, L"Its strength is at most 1");
    Assert::AreEqual(static_cast<float>(NeuronClient::STAR_PERIOD_SECONDS - 1.0), corona.thickness, 1e-3f,
                     L"A time before the period's start wraps into it");

    NeuronClient::DrawList copy;
    copy.Append(draw);
    Assert::IsTrue(copy.Batches().size() == 4 && copy.Batches()[1].kind == BatchKind::Stars &&
                   copy.Batches()[2].kind == BatchKind::Coronas);
  }

  TEST_METHOD(AMeshPassIsABatchOfItsOwnInItsPlace)
  {
    // ADR-072: solids are drawn where the list has them, after what came before and before what comes after, and
    // each pass keeps its own scene and its own run of instances.
    NeuronClient::DrawList draw;
    const Color white = {1, 1, 1, 1};
    NeuronClient::MeshScene scene;
    scene.clip[0] = 2.0f;
    std::vector<NeuronClient::MeshInstance> instances(3);
    instances[1].part = 4;
    instances[2].lamp = 1.0f;

    draw.FillSurface({50, 50}, 40, NeuronClient::SurfacePalette::IceShell, 1u, white, 0.0f, 0.0f, 1.0f);
    draw.DrawMeshes(scene, instances);
    draw.DrawMeshes(scene, {});
    draw.FillRect({0, 0, 10, 10}, white);

    const std::vector<NeuronClient::Batch>& batches = draw.Batches();
    Assert::AreEqual(std::size_t{3}, batches.size(), L"A pass of nothing is not a pass");
    Assert::IsTrue(batches[0].kind == BatchKind::Surfaces);
    Assert::IsTrue(batches[1].kind == BatchKind::Meshes && batches[1].first == 0 && batches[1].count == 1);
    Assert::IsTrue(batches[2].kind == BatchKind::Shapes);
    Assert::AreEqual(std::size_t{2}, draw.Shapes().size(), L"A mesh pass adds no shape");
    Assert::AreEqual(std::size_t{1}, draw.MeshPasses().size());
    Assert::AreEqual(std::size_t{3}, draw.MeshPasses()[0].count);
    Assert::AreEqual(2.0f, draw.MeshPasses()[0].scene.clip[0]);
    Assert::AreEqual(4U, draw.Meshes()[1].part);

    // A second pass straight after is another pass of the same batch, with the instances after the first's.
    draw.DrawMeshes(scene, std::span(instances).first(2));
    draw.DrawMeshes(scene, std::span(instances).last(1));
    Assert::IsTrue(draw.Batches().back().kind == BatchKind::Meshes && draw.Batches().back().first == 1 && draw.Batches().back().count == 2);
    Assert::AreEqual(std::size_t{5}, draw.MeshPasses()[2].first);
    Assert::AreEqual(1.0f, draw.Meshes()[5].lamp);

    // Appended, the passes keep their place among the other batches and their instances.
    NeuronClient::DrawList copy;
    copy.DrawMeshes(scene, std::span(instances).first(1));
    copy.Append(draw);
    Assert::AreEqual(std::size_t{4}, copy.MeshPasses().size());
    Assert::AreEqual(std::size_t{7}, copy.Meshes().size());
    Assert::IsTrue(copy.Batches()[0].kind == BatchKind::Meshes && copy.Batches()[1].kind == BatchKind::Surfaces);
    Assert::IsTrue(copy.Batches()[2].kind == BatchKind::Meshes && copy.Batches()[2].first == 1);
    Assert::AreEqual(std::size_t{1}, copy.MeshPasses()[1].first);
    Assert::AreEqual(4U, copy.Meshes()[2].part);

    draw.Clear();
    Assert::IsTrue(draw.MeshPasses().empty() && draw.Meshes().empty());
  }

  TEST_METHOD(AViewBasisSplitsBatchesAndTheIdentityIsTheDefault)
  {
    // ADR-045: what is drawn after SetViewBasis is laid on it, in batches of its own; the identity,
    // index 0, is what every screen but the 3D system view draws with.
    NeuronClient::DrawList draw;
    const Color white = {1, 1, 1, 1};
    NeuronClient::ViewBasis turned;
    turned.right = {0.0f, 1.0f, 0.0f};
    turned.up = {0.0f, 0.0f, 1.0f};
    turned.toward = {1.0f, 0.0f, 0.0f};
    draw.FillSurface({50, 50}, 40, NeuronClient::SurfacePalette::Rust, 1u, white, 0.0f, 0.0f, 1.0f);
    draw.SetViewBasis(turned);
    draw.FillBackdrop({0, 0, 640, 480}, 900.0f, 45.0f, white);
    draw.FillSurface({150, 50}, 40, NeuronClient::SurfacePalette::Ice, 2u, white, 0.0f, 0.0f, 1.0f);
    draw.SetViewBasis({});
    draw.FillSurface({250, 50}, 40, NeuronClient::SurfacePalette::Ash, 3u, white, 0.0f, 0.0f, 1.0f);

    const std::vector<NeuronClient::Batch>& batches = draw.Batches();
    Assert::AreEqual(std::size_t{4}, batches.size(), L"A surface on another basis is a batch of its own");
    Assert::AreEqual(std::size_t{0}, batches[0].basis);
    Assert::IsTrue(batches[1].kind == BatchKind::Backdrop && batches[1].basis == 1);
    Assert::IsTrue(batches[2].kind == BatchKind::Surfaces && batches[2].basis == 1);
    Assert::IsTrue(batches[3].kind == BatchKind::Surfaces && batches[3].basis == 0, L"Setting the identity again reuses it");
    Assert::AreEqual(std::size_t{2}, draw.Bases().size());
    Assert::IsTrue(draw.Bases()[1] == turned);
    const NeuronClient::ShapeInstance& sky = draw.Shapes()[1];
    Assert::IsTrue(sky.kind == NeuronClient::ShapeKind::Backdrop);
    Assert::AreEqual(900.0f, sky.radius, 1e-6f, L"The focal length rides in the radius");
    Assert::AreEqual(45.0f, sky.thickness, 1e-6f, L"and a star cell's side in the thickness");
    Assert::AreEqual(640.0f, sky.x1, 1e-6f);

    NeuronClient::DrawList copy;
    copy.FillCircle({5, 5}, 3, white);
    copy.Append(draw);
    copy.FillCircle({5, 5}, 3, white);
    Assert::IsTrue(copy.Batches()[2].basis != 0 && copy.BasisAt(copy.Batches()[2].basis) == turned, L"Append keeps a batch's basis");
    Assert::AreEqual(std::size_t{0}, copy.Batches().back().basis, L"and what follows it is on the basis before it");
    draw.Clear();
    Assert::IsTrue(draw.Bases().empty(), L"Clear allocates nothing");
  }

  TEST_METHOD(AClearedListDrawsOnTheIdentityBasis)
  {
    // ADR-045: Clear is noexcept and allocates nothing, so it leaves no bases; whatever is drawn after
    // it, and any index the list does not hold, is on the identity.
    NeuronClient::DrawList draw;
    const Color white = {1, 1, 1, 1};
    NeuronClient::ViewBasis turned;
    turned.right = {0.0f, 1.0f, 0.0f};
    turned.up = {0.0f, 0.0f, 1.0f};
    turned.toward = {1.0f, 0.0f, 0.0f};
    draw.SetViewBasis(turned);
    draw.FillSurface({50, 50}, 40, NeuronClient::SurfacePalette::Rust, 1u, white, 0.0f, 0.0f, 1.0f);
    draw.Clear();
    draw.FillSurface({50, 50}, 40, NeuronClient::SurfacePalette::Rust, 1u, white, 0.0f, 0.0f, 1.0f);
    Assert::AreEqual(std::size_t{1}, draw.Batches().size());
    Assert::AreEqual(std::size_t{0}, draw.Batches()[0].basis);
    Assert::IsTrue(draw.BasisAt(draw.Batches()[0].basis) == NeuronClient::ViewBasis{});
    Assert::IsTrue(draw.BasisAt(99) == NeuronClient::ViewBasis{}, L"An index the list does not hold is the identity");

    // Setting a basis after Clear puts the identity back at 0 first.
    draw.SetViewBasis(turned);
    draw.FillSurface({150, 50}, 40, NeuronClient::SurfacePalette::Ice, 2u, white, 0.0f, 0.0f, 1.0f);
    Assert::AreEqual(std::size_t{1}, draw.Batches().back().basis);
    Assert::IsTrue(draw.BasisAt(0) == NeuronClient::ViewBasis{} && draw.BasisAt(1) == turned);
  }

  TEST_METHOD(ANearSurfaceCarriesItsCameraOnABasisOfItsOwn)
  {
    // C-19 (ADR-041): the ground seen from close is drawn over its area by the planets pipeline, on a basis whose right
    // and up are a pixel long and which carries the eye's distance, and what follows is laid on the basis before it.
    NeuronClient::DrawList draw;
    NeuronClient::NearBodyView view;
    view.focalPixels = 500.0f;
    view.distanceRadii = 1.12f;
    view.axisOffsetPixels = {0.0f, 40.0f};
    draw.FillSurfaceNear({0, 0, 800, 600}, view, NeuronClient::SurfacePalette::IceShell, 3354u, {1, 1, 1, 1}, -0.5f, 0.3f, -0.8f);
    Assert::AreEqual(std::size_t{1}, draw.Shapes().size());
    const NeuronClient::ShapeInstance& shape = draw.Shapes().front();
    Assert::IsTrue(shape.kind == NeuronClient::ShapeKind::SurfaceNearBehind, L"Its light beyond the view");
    Assert::AreEqual(800.0f, shape.x1);
    const NeuronClient::ViewBasis basis = draw.BasisAt(draw.Batches().front().basis);
    Assert::AreEqual(1.0f / 500.0f, basis.right[0], 1e-9f);
    Assert::AreEqual(1.0f / 500.0f, basis.up[1], 1e-9f);
    Assert::AreEqual(1.0f, basis.toward[2]);
    Assert::AreEqual(1.12f, basis.bodyDistanceRadii);
    Assert::AreEqual(40.0f, basis.axisOffsetPixels[1]);
    draw.FillRect({0, 0, 10, 10}, {1, 1, 1, 1});
    Assert::AreEqual(std::size_t{0}, draw.Batches().back().basis, L"The basis before it is back");

    // D456: ground with relief says so with its palette, which the shader unpacks (PlanetPS.hlsl).
    view.relief = true;
    draw.FillSurfaceNear({0, 0, 800, 600}, view, NeuronClient::SurfacePalette::IceShell, 3354u, {1, 1, 1, 1}, -0.5f, 0.3f, -0.8f);
    const float plain = draw.Shapes()[0].radius;
    const float carved = draw.Shapes()[2].radius;
    Assert::AreEqual(static_cast<float>(NeuronClient::SURFACE_RELIEF_SPAN * NeuronClient::SURFACE_SEED_SPAN), carved - plain);
  }

  TEST_METHOD(ColorsArePremultipliedAndInvisibleThingsAreDropped)
  {
    NeuronClient::DrawList draw;
    draw.FillRect({0, 0, 10, 10}, {1.0f, 0.5f, 0.0f, 0.5f});
    draw.FillRect({0, 0, 10, 10}, {1.0f, 1.0f, 1.0f, 0.0f});
    draw.Text(L"", {}, {0, 0, 10, 10}, {1, 1, 1, 1});
    Assert::AreEqual(std::size_t{1}, draw.Shapes().size());
    Assert::AreEqual(std::size_t{0}, draw.Texts().size());
    Assert::AreEqual(0.5, static_cast<double>(draw.Shapes()[0].color[0]), 1e-6);
    Assert::AreEqual(0.25, static_cast<double>(draw.Shapes()[0].color[1]), 1e-6);
    Assert::AreEqual(0.5, static_cast<double>(draw.Shapes()[0].color[3]), 1e-6);
  }

  TEST_METHOD(GradientAndPlanetMaterialsKeepTheInstancingContract)
  {
    NeuronClient::DrawList draw;
    draw.FillGradient({0, 0, 100, 50}, {0.4f, 0.6f, 0.8f, 0.5f}, 0.63f, 3.0f);
    draw.FillPlanet({30, 30}, 12, NeuronClient::PlanetMaterial::Ocean, {1, 1, 1, 1}, 3, 0, -4);
    draw.FillPlanet({30, 30}, 12, NeuronClient::PlanetMaterial::Rock, {1, 1, 1, 1}, 0, 0, 1);
    draw.FillPlanet({30, 30}, 12, NeuronClient::PlanetMaterial::Ice, {1, 1, 1, 1}, 0, 0, 1);
    draw.FillPlanet({30, 30}, 12, NeuronClient::PlanetMaterial::Ocean, {1, 1, 1, 0}, 0, 0, 1);
    Assert::AreEqual(std::size_t{4}, draw.Shapes().size());
    Assert::AreEqual(std::size_t{1}, draw.Batches().size());
    Assert::AreEqual(std::size_t{48}, sizeof(NeuronClient::ShapeInstance));
    Assert::IsTrue(draw.Shapes()[0].kind == NeuronClient::ShapeKind::GradientBox);
    Assert::AreEqual(0.63f, draw.Shapes()[0].padding, 1e-6f);
    Assert::AreEqual(0.2f, draw.Shapes()[0].color[0], 1e-6f);
    Assert::IsTrue(draw.Shapes()[1].kind == NeuronClient::ShapeKind::OceanBehind);
    Assert::IsTrue(draw.Shapes()[2].kind == NeuronClient::ShapeKind::RockFront);
    Assert::IsTrue(draw.Shapes()[3].kind == NeuronClient::ShapeKind::IceFront);
    Assert::AreEqual(0.6f, draw.Shapes()[1].thickness, 1e-6f);
  }

  TEST_METHOD(APolylineIsChordsEndToEndThatSkipTheShortOnes)
  {
    // ADR-051: a ring is one polyline of flat-ended chords, each starting where the last ended, so
    // none overlaps the next; a piece shorter than the least chord is merged into the next.
    NeuronClient::DrawList draw;
    const std::vector<NeuronClient::Point> points = {{0, 0}, {10, 0}, {11, 0}, {20, 0}, {20, 10}};
    draw.Polyline(points, 1.0f, {1, 1, 1, 0.5f}, 4.0f);
    const std::vector<NeuronClient::ShapeInstance>& shapes = draw.Shapes();
    Assert::AreEqual(std::size_t{3}, shapes.size());
    for (const NeuronClient::ShapeInstance& shape : shapes)
    {
      Assert::IsTrue(shape.kind == NeuronClient::ShapeKind::Chord);
      Assert::AreEqual(0.5, static_cast<double>(shape.radius), 1e-6);
    }
    Assert::AreEqual(10.0, static_cast<double>(shapes[0].x1), 1e-6);
    Assert::AreEqual(10.0, static_cast<double>(shapes[1].x0), 1e-6, L"Each chord starts where the last ended");
    Assert::AreEqual(20.0, static_cast<double>(shapes[1].x1), 1e-6, L"The 1 px piece is merged");
    Assert::AreEqual(10.0, static_cast<double>(shapes[2].y1), 1e-6, L"The last point is always reached");
    Assert::AreEqual(1u, static_cast<unsigned>(draw.Batches().size()));
  }

  TEST_METHOD(ACircleIsABoxRoundedByItsRadius)
  {
    NeuronClient::DrawList draw;
    draw.StrokeCircle({50, 60}, 20, 2, {1, 1, 1, 1});
    const NeuronClient::ShapeInstance& circle = draw.Shapes()[0];
    Assert::IsTrue(circle.kind == NeuronClient::ShapeKind::Box);
    Assert::AreEqual(30.0, static_cast<double>(circle.x0), 1e-6);
    Assert::AreEqual(80.0, static_cast<double>(circle.y1), 1e-6);
    Assert::AreEqual(20.0, static_cast<double>(circle.radius), 1e-6);
    Assert::AreEqual(2.0, static_cast<double>(circle.thickness), 1e-6);
  }

  TEST_METHOD(TheAtlasPacksWithoutOverlapAndSaysWhenFull)
  {
    NeuronClient::AtlasPacker packer(64, 32, 1);
    std::vector<std::pair<NeuronClient::AtlasSlot, std::uint32_t>> placed;
    for (std::uint32_t index = 0; index < 100; ++index)
    {
      const std::uint32_t height = 6 + index % 3;
      const std::optional<NeuronClient::AtlasSlot> slot = packer.Place(9, height);
      if (!slot.has_value())
      {
        break;
      }
      placed.emplace_back(*slot, height);
    }
    Assert::IsTrue(placed.size() > 4);
    Assert::IsTrue(placed.size() < 100);
    for (std::size_t a = 0; a < placed.size(); ++a)
    {
      const auto& [slotA, heightA] = placed[a];
      Assert::IsTrue(slotA.x + 9 <= 64 && slotA.y + heightA <= 32);
      for (std::size_t b = a + 1; b < placed.size(); ++b)
      {
        const auto& [slotB, heightB] = placed[b];
        const bool apart =
          slotA.x + 9 < slotB.x + 1 || slotB.x + 9 < slotA.x + 1 || slotA.y + heightA < slotB.y + 1 || slotB.y + heightB < slotA.y + 1;
        Assert::IsTrue(apart);
      }
    }

    Assert::IsFalse(packer.Place(80, 4).has_value());
    packer.Clear();
    const std::optional<NeuronClient::AtlasSlot> first = packer.Place(9, 6);
    if (!first.has_value())
    {
      throw std::logic_error("A cleared atlas refused a glyph.");
    }
    Assert::AreEqual(std::uint32_t{0}, first->x);
    Assert::AreEqual(std::uint32_t{0}, first->y);
  }

  // MvpPlan S5.4 (ADR-021): a lit sphere is one shape of the shapes pipeline, its light in the
  // instance's spare fields and the side the light is on in its kind.
  TEST_METHOD(ASphereCarriesItsLight)
  {
    NeuronClient::DrawList draw;
    draw.FillSphere({50.0f, 60.0f}, 10.0f, {1.0f, 0.5f, 0.25f, 1.0f}, 3.0f, 0.0f, 4.0f);
    draw.FillSphere({50.0f, 60.0f}, 10.0f, {1.0f, 0.5f, 0.25f, 1.0f}, 0.0f, 1.0f, -1.0f);
    draw.FillSphere({50.0f, 60.0f}, 10.0f, {1.0f, 0.5f, 0.25f, 1.0f}, 0.0f, 0.0f, 0.0f);
    Assert::AreEqual(std::size_t{3}, draw.Shapes().size());
    Assert::AreEqual(std::size_t{1}, draw.Batches().size());

    const NeuronClient::ShapeInstance& front = draw.Shapes()[0];
    Assert::IsTrue(front.kind == NeuronClient::ShapeKind::SphereFront);
    Assert::AreEqual(40.0f, front.x0);
    Assert::AreEqual(70.0f, front.y1);
    Assert::AreEqual(10.0f, front.radius);
    Assert::AreEqual(0.6f, front.thickness, 1e-6f);
    Assert::AreEqual(0.0f, front.padding, 1e-6f);

    const NeuronClient::ShapeInstance& behind = draw.Shapes()[1];
    Assert::IsTrue(behind.kind == NeuronClient::ShapeKind::SphereBehind);
    Assert::AreEqual(static_cast<float>(1.0 / std::sqrt(2.0)), behind.padding, 1e-6f);

    // A light of no length is straight at the viewer.
    const NeuronClient::ShapeInstance& none = draw.Shapes()[2];
    Assert::IsTrue(none.kind == NeuronClient::ShapeKind::SphereFront);
    Assert::AreEqual(0.0f, none.thickness);
    Assert::AreEqual(0.0f, none.padding);
  }
};

} // namespace NeuronClientTests
