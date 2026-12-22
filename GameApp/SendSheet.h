#pragma once

#include "BaseModel.h"
#include "Ui.h"

#include <cstdint>
#include <optional>
#include <span>

namespace GameApp
{

/// What the send sheet asks for on one frame.
struct SendSheetResult
{
  bool close = false;
  std::optional<SendOption> send; // "Send" was pressed on this option
};

/// The sheet that sends a docked ship (SA.3, D166). It is opened on a SendRequest: from the ships
/// strip with a ship, from the system map's "Send a ship here" with a body, and offers every send that
/// fits: where to, on which errand, when it lands and the propellant it burns, or why not. Every
/// figure on it is the base model's (SendOption); the sheet works none out.
///
/// A caller outside the base view opens it the same way: SendSheet::Open with the request, then Show
/// with BaseOrders::SendOptions of that request each frame, and BaseOrders::SendShip on a send.
class SendSheet
{
public:
  void Open(const SendRequest& _request) noexcept
  {
    m_request = _request;
  }
  void Close() noexcept
  {
    m_request.reset();
  }
  [[nodiscard]] const std::optional<SendRequest>& Request() const noexcept
  {
    return m_request;
  }

  /// _options are BaseOrders::SendOptions of Request(), and _thrusts BaseOrders::sendThrusts. With more
  /// than one, a row chooses among them, and the request asks for the one chosen from the next frame on
  /// (D425).
  SendSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base,
                       std::span<const SendOption> _options, std::span<const std::int32_t> _thrusts);

private:
  std::optional<SendRequest> m_request;
};

} // namespace GameApp
