#pragma once

#include "BaseModel.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>

namespace GameApp
{

/// A module the board's row was tapped for, and the site its next level goes on.
struct BoardChoice
{
  std::uint32_t site = WALLS;
  ModuleKind kind = ModuleKind::Command;
};

/// What the board asks for on one frame.
struct BoardSheetResult
{
  bool close = false;
  std::optional<BoardChoice> open; // a row was tapped: the site's sheet, on that module's next level
  bool ground = false;             // the power was tapped: the ground's sheet (C-61)
};

/// The board (Game/Station-Work.md, "The board"): every kind of module and each level its table has
/// (D287), in one sheet. A level stands, is queued, can be queued now, waits on the queue, a site,
/// staff or goods, follows the level below it, or is locked, and the row says by what. Sites and staff
/// are counts used and held. A row whose next level can be queued opens the site's sheet on it. Every
/// figure on it is the base model's (BoardRow); the sheet works none out.
class BoardSheet
{
public:
  void Open() noexcept
  {
    m_open = true;
    m_firstRow = 0;
  }
  void Close() noexcept
  {
    m_open = false;
  }
  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_open;
  }

  BoardSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, std::span<const BoardRow> _rows);

private:
  bool m_open = false;
  std::size_t m_firstRow = 0; // the first row shown, when they do not all fit
};

/// What a row of the board says under its levels: its next level, and the first lock above it.
[[nodiscard]] std::wstring BoardRowText(const BoardRow& _row, const BaseSnapshot& _base);

/// A module's name and the levels it stands at: "Mine 3 · 1", "Lab", "Shield 2".
[[nodiscard]] std::wstring BoardRowName(const BoardRow& _row);

} // namespace GameApp
