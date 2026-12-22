#pragma once

#include "BaseModel.h"
#include "PlaceView.h"
#include "Report.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "Ui.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

/// A record of the missing radio in the client's words (D423): the engine knows only its key.
struct DiscoveryText
{
  std::wstring_view title; // "A voice above Veil"
  std::wstring_view news;  // its one line on the rail
  std::wstring_view body;  // the record, fifty words at most (Game/Story.md, section 4)
};

[[nodiscard]] DiscoveryText DiscoveryTextOf(CommonLogic::DiscoveryRecord _record) noexcept;

/// The site at _body that the seat knows of and has not heard the finding of, by the seat's first base as
/// its home. Nothing outside Valen, whose story it is.
[[nodiscard]] std::optional<CommonLogic::DiscoveryRecord> KnownSiteAt(const CommonLogic::PlaceView& _view, CommonLogic::SystemKind _system,
                                                                      CommonLogic::BodyId _body);

/// What a body's card offers of the story: "Look at the dark ship" for a site, "What we found here" where a
/// record was made; empty for neither.
[[nodiscard]] std::wstring DiscoveryLabel(const CommonLogic::PlaceView& _view, CommonLogic::SystemKind _system, CommonLogic::BodyId _body);

/// "News" for each record heard, and for the dark ship while a survey ship is docked beside it.
void AppendDiscoveryNews(std::vector<RailItem>& _items, const SeatFeed& _feed);

/// What the sheet asks for in one frame.
struct DiscoverySheetResult
{
  std::optional<std::uint32_t> inspect;    // this ship inspects the site
  std::optional<CommonLogic::BodyId> show; // this body on the map, and the sheet closes
  bool close = false;
};

/// The sheet of the missing radio over the map (D423): a site with what inspecting it costs, or one of the
/// records heard, each with where it leads and the ones before and after it.
class DiscoverySheet
{
public:
  /// On _body: its site, while it has one to inspect, and otherwise the last record made there.
  void Open(CommonLogic::BodyId _body) noexcept
  {
    m_body = _body;
    m_record.reset();
  }
  void OpenRecord(CommonLogic::BodyId _body, CommonLogic::DiscoveryRecord _record) noexcept
  {
    m_body = _body;
    m_record = _record;
  }
  void Close() noexcept
  {
    m_body.reset();
    m_record.reset();
  }
  [[nodiscard]] const std::optional<CommonLogic::BodyId>& Body() const noexcept
  {
    return m_body;
  }

  /// _offer is what the seat's bases have at the sheet's body to inspect it with.
  [[nodiscard]] DiscoverySheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed,
                                          const InspectOffer& _offer, CommonLogic::SimDuration _startSinceMonday);

private:
  void ShowSite(NeuronClient::Ui& _ui, const NeuronClient::Rect& _page, CommonLogic::DiscoveryRecord _site, const SeatFeed& _feed,
                const InspectOffer& _offer, CommonLogic::SimDuration _startSinceMonday, DiscoverySheetResult& _result);
  void ShowRecord(NeuronClient::Ui& _ui, const NeuronClient::Rect& _page, const CommonLogic::DiscoveryReading& _reading,
                  const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday, DiscoverySheetResult& _result);

  std::optional<CommonLogic::BodyId> m_body;
  std::optional<CommonLogic::DiscoveryRecord> m_record; // the record shown; nothing while it follows the body
};

} // namespace GameApp
