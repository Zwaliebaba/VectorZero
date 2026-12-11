#pragma once

#include "BaseModel.h"
#include "Order.h"
#include "Ui.h"

#include <cstdint>
#include <optional>

namespace GameApp
{

/// What the request sheet asks for on one frame.
struct RequestSheetResult
{
  bool close = false;
  std::optional<CommonLogic::OrderRequest> send;      // "Send" was pressed: the drafted order, or the load the seat split
  bool refuse = false;                                // "Refuse" was pressed
  bool grant = false;                                 // "Grant" was pressed: leave to found (D243)
  std::optional<SendRequest> alterShip;               // "Alter" on reinforcements: the drafted ship's send sheet (D243)
  std::optional<CommonLogic::GovernorPlan> alterPlan; // "Alter" on a project: the drafted plan, for the plan sheet (SB.9)
};

/// The sheet a request of the rail opens (D114, SB.6, ADR-062): what the governor asks and the order
/// it drafted, and Send, Alter or Refuse, or for leave to found, Grant or Refuse (D243). Alter opens
/// the seat's editor for the order: the send sheet for reinforcements, the load split here for a
/// cargo, and the colony's plan sheet for a project (SB.9, ADR-069). Every figure on it is the base
/// model's (RequestCard).
class RequestSheet
{
public:
  void Open(std::uint32_t _request) noexcept
  {
    m_request = _request;
    m_splitting = false;
  }
  void Close() noexcept
  {
    m_request.reset();
    m_splitting = false;
  }
  [[nodiscard]] std::optional<std::uint32_t> Request() const noexcept
  {
    return m_request;
  }

  [[nodiscard]] RequestSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base,
                                        const RequestCard& _card);

  /// The load _card's cargo carries with _materialsTenths and _propellantTenths in its hold,
  /// held to what the base can spare and to one hold (D243).
  [[nodiscard]] static CommonLogic::OrderRequest Split(const RequestCard& _card, std::int64_t _materialsTenths,
                                                       std::int64_t _propellantTenths);

private:
  std::optional<std::uint32_t> m_request;
  bool m_splitting = false;           // the load split is open
  std::int64_t m_materialsTenths = 0; // the split's load, while it is open
  std::int64_t m_propellantTenths = 0;
};

} // namespace GameApp
