#pragma once

#include "Desk.h"
#include "SeatFeed.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

/// What the desk did on one frame, for the visit's record (section 15).
struct DeskResult
{
  bool entryOpened = false; // an entry was opened
  std::uint32_t ordersSent = 0;
};

/// The seat's first page (MvpPlan 3.5, 3.10): the four groups of the desk and the line that ends
/// it, and an opened entry beside them, or after them on one column. An entry of the second or
/// third group shows its report, its ledger and the responses, with "make standing for this
/// region"; an operation shows its marks.
class DeskScreen
{
public:
  DeskResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders);

  /// The text of each line of _desk, as the list shows it.
  [[nodiscard]] static std::vector<std::wstring> Lines(const CommonLogic::Desk& _desk, const SeatFeed& _feed);

private:
  /// Which entry is open, by what it is rather than where it stands, so that it stays open as the
  /// desk is read again and its lines move.
  struct EntryKey
  {
    CommonLogic::DeskGroup group = CommonLogic::DeskGroup::InMotion;
    std::uint64_t first = 0;  // an operation, a region, an opportunity
    std::uint32_t second = 0; // a situation

    [[nodiscard]] friend constexpr bool operator==(const EntryKey&, const EntryKey&) noexcept = default;
  };

  [[nodiscard]] static EntryKey KeyOf(const CommonLogic::DeskEntry& _entry) noexcept;

  void ShowEntry(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::DeskEntry& _entry, const SeatFeed& _feed,
                 const SeatOrders& _orders, bool _withBack, DeskResult& _result);
  /// A report of a region: its ledger and the answers that can still be sent. Returns the bottom.
  float ShowReport(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, float _top, const CommonLogic::SituationReading& _reading,
                   bool _decide, const SeatFeed& _feed, const SeatOrders& _orders, DeskResult& _result);

  NeuronClient::Ui::ListState m_list;
  std::optional<EntryKey> m_open;
  bool m_entryShown = false; // on one column: the entry is shown in place of the list
  bool m_makeStanding = false;
  std::size_t m_report = 0; // the report of a region's line that is open
  std::wstring m_status;
};

} // namespace GameApp
