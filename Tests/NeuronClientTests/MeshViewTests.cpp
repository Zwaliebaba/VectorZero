#include "pch.h"

#include "MeshView.h"

#include <array>
#include <cmath>
#include <numbers>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::MeshAxis;
using NeuronClient::MeshTransform;

namespace NeuronClientTests
{

namespace
{

constexpr double HALF_PI = std::numbers::pi / 2.0;
constexpr float TOLERANCE = 1e-4f;

void AreNear(const std::array<float, 3>& _expected, const std::array<float, 3>& _actual)
{
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    Assert::AreEqual(_expected[axis], _actual[axis], TOLERANCE);
  }
}

} // namespace

// ADR-072: the arithmetic of the mesh pipeline's views, in the baked table's right-handed space.
TEST_CLASS(MeshViewTests)
{
public:
  TEST_METHOD(ATurnIsTheRightHands)
  {
    // A quarter turn about each axis carries the next axis to the one after: X to Y about Z, Y to Z about X, Z to X about Y.
    AreNear({0.0f, 1.0f, 0.0f}, NeuronClient::MeshPointAt(NeuronClient::MeshTurned(MeshAxis::Z, HALF_PI), {1.0f, 0.0f, 0.0f}));
    AreNear({0.0f, 0.0f, 1.0f}, NeuronClient::MeshPointAt(NeuronClient::MeshTurned(MeshAxis::X, HALF_PI), {0.0f, 1.0f, 0.0f}));
    AreNear({1.0f, 0.0f, 0.0f}, NeuronClient::MeshPointAt(NeuronClient::MeshTurned(MeshAxis::Y, HALF_PI), {0.0f, 0.0f, 1.0f}));
  }

  TEST_METHOD(ThenDoesTheFirstFirst)
  {
    // Turned a quarter about Y and then moved: a point on +X goes to -Z, and from there by the move.
    const MeshTransform turned = NeuronClient::MeshTurned(MeshAxis::Y, HALF_PI);
    const MeshTransform moved = NeuronClient::MeshMoved(10.0f, 20.0f, 30.0f);
    AreNear({10.0f, 20.0f, 29.0f}, NeuronClient::MeshPointAt(NeuronClient::MeshThen(turned, moved), {1.0f, 0.0f, 0.0f}));
    // Moved and then turned: the move is turned with it.
    AreNear({30.0f, 20.0f, -11.0f}, NeuronClient::MeshPointAt(NeuronClient::MeshThen(moved, turned), {1.0f, 0.0f, 0.0f}));
    AreNear({1.0f, 2.0f, 3.0f}, NeuronClient::MeshPointAt(NeuronClient::MESH_IDENTITY, {1.0f, 2.0f, 3.0f}));
  }

  TEST_METHOD(AStretchIsAlongItsAxisAlone)
  {
    // The build frame and the Shield are stretched along the spire and then placed.
    const MeshTransform stretched = NeuronClient::MeshStretched(1.0f, 2.5f, 1.0f);
    AreNear({3.0f, 10.0f, -5.0f}, NeuronClient::MeshPointAt(stretched, {3.0f, 4.0f, -5.0f}));
    const MeshTransform placed = NeuronClient::MeshThen(stretched, NeuronClient::MeshMoved(0.0f, 100.0f, 0.0f));
    AreNear({3.0f, 110.0f, -5.0f}, NeuronClient::MeshPointAt(placed, {3.0f, 4.0f, -5.0f}));
  }

  TEST_METHOD(TheCameraSeesItsTargetInTheMiddle)
  {
    const NeuronClient::ClipTransform clip =
      NeuronClient::MeshLookAt({0.0, 50.0, 1'000.0}, {0.0, 50.0, 0.0}, {0.0, 1.0, 0.0}, std::numbers::pi / 6.0, 1.6, 500.0, 1'500.0);
    const std::array<float, 4> middle = NeuronClient::MeshClipAt(clip, {0.0f, 50.0f, 0.0f});
    Assert::AreEqual(0.0f, middle[0], TOLERANCE);
    Assert::AreEqual(0.0f, middle[1], TOLERANCE);
    Assert::AreEqual(1'000.0f, middle[3], 1e-2f, L"w is the distance in front of the camera");
    Assert::IsTrue(middle[2] > 0.0f && middle[2] < 1.0f);
  }

  TEST_METHOD(RightIsRightAndUpIsUp)
  {
    // The camera looks down -Z from +Z: the world's +X is the view's right and +Y its top, so nothing is mirrored
    // and a face that is counter-clockwise in the world is counter-clockwise on the screen.
    const NeuronClient::ClipTransform clip =
      NeuronClient::MeshLookAt({0.0, 0.0, 1'000.0}, {0.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, std::numbers::pi / 6.0, 2.0, 100.0, 2'000.0);
    Assert::IsTrue(NeuronClient::MeshClipAt(clip, {100.0f, 0.0f, 0.0f})[0] > 0.0f);
    Assert::IsTrue(NeuronClient::MeshClipAt(clip, {0.0f, 100.0f, 0.0f})[1] > 0.0f);

    // The view is 30 degrees from top to bottom: a point at the edge of it, 1000 m away, is at the top of clip space,
    // and with a view twice as wide as tall the same point across is halfway to the side.
    const float edge = 1'000.0f * static_cast<float>(std::tan(std::numbers::pi / 12.0));
    Assert::AreEqual(1.0f, NeuronClient::MeshClipAt(clip, {0.0f, edge, 0.0f})[1], TOLERANCE);
    Assert::AreEqual(0.5f, NeuronClient::MeshClipAt(clip, {edge, 0.0f, 0.0f})[0], TOLERANCE);
  }

  TEST_METHOD(DepthRunsFromTheNearPlaneToTheFar)
  {
    const NeuronClient::ClipTransform clip =
      NeuronClient::MeshLookAt({0.0, 0.0, 1'000.0}, {0.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, std::numbers::pi / 6.0, 1.0, 400.0, 1'600.0);
    Assert::AreEqual(0.0f, NeuronClient::MeshClipAt(clip, {0.0f, 0.0f, 600.0f})[2], TOLERANCE, L"The near plane is depth 0");
    Assert::AreEqual(1.0f, NeuronClient::MeshClipAt(clip, {0.0f, 0.0f, -600.0f})[2], TOLERANCE, L"The far plane is depth 1");
    const float nearer = NeuronClient::MeshClipAt(clip, {0.0f, 0.0f, 100.0f})[2];
    const float farther = NeuronClient::MeshClipAt(clip, {0.0f, 0.0f, -100.0f})[2];
    Assert::IsTrue(nearer < farther, L"What is nearer has the lesser depth: the pipeline keeps the least");
    Assert::IsTrue(NeuronClient::MeshClipAt(clip, {0.0f, 0.0f, 1'200.0f})[3] <= 0.0f, L"Behind the camera, w is not positive");
  }
};

} // namespace NeuronClientTests
