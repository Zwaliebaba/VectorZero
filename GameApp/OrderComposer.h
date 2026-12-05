#pragma once

#include "Ids.h"
#include "OperationPlan.h"
#include "Order.h"
#include "SeatFeed.h"
#include "StarSystem.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

/// What the composer did on one frame.
struct ComposerResult
{
  bool sent = false;  // the operation was sent
  bool close = false; // the player is done with the composer
};

/// An operation, every field a choice from a list (MvpPlan 3.10, D40): the aim, the force, the
/// target, three thrust buttons each with its arrival, its propellant and from how far it is seen,
/// the end condition, the reports it will send, and what its absence leaves without relief.
class OrderComposer
{
public:
  /// Starts a new operation, for _force and to _target where they are given.
  void Open(std::optional<CommonLogic::ForceId> _force, std::optional<CommonLogic::BodyId> _target, const CommonLogic::SeatBrief& _brief);

  ComposerResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders);

  /// The operation as it is set now, with the thrust of the _thrust-th button.
  [[nodiscard]] CommonLogic::OrderRequest Request(const SeatFeed& _feed, std::size_t _thrust) const;

  /// The settlements whose response line the force's absence makes worse, by name.
  [[nodiscard]] std::vector<std::wstring> LeftWithoutRelief(const SeatFeed& _feed) const;

private:
  std::size_t m_aim = 0;
  std::size_t m_force = 0;  // in the brief's forces
  std::size_t m_region = 0; // a founding's governor, in the brief's regions
  std::size_t m_target = 0; // a body of the client's Arden
  std::size_t m_thrust = 0; // of OPERATION_THRUSTS_MILLI_G
  std::size_t m_end = 0;
  std::int64_t m_returnDays = 3;
  std::uint32_t m_convoy = 0;
  std::wstring m_status;
};

} // namespace GameApp
