#pragma once

#include "SeatFeed.h"
#include "Ui.h"

#include <string>
#include <vector>

namespace GameApp
{

/// What is expected and when, grouped as today, tomorrow, this week and later (MvpPlan 3.10): every
/// report of an operation, acknowledgement and result the seat has not yet heard, by when it is
/// due, with those past their time marked overdue.
class ExpectedScreen
{
public:
  void Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed);

  /// The rows of the list, each led by its group: "Today · 13:00 · Word that ...".
  [[nodiscard]] static std::vector<std::wstring> Rows(const SeatFeed& _feed);

private:
  NeuronClient::Ui::ListState m_list;
};

} // namespace GameApp
