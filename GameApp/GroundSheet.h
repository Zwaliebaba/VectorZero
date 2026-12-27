#pragma once

#include "BaseModel.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace GameApp
{

/// An action the ground's sheet was tapped for, on its field.
struct GroundChoice
{
  std::int32_t field = 0;
  GroundAction action;
};

/// What the ground's sheet asks for on one frame.
struct GroundSheetResult
{
  bool close = false;
  std::optional<GroundChoice> act;    // an allowed action was tapped
  std::optional<std::uint32_t> works; // "Upgrade" was tapped: the site of the field's works, for its own sheet (D440)
};

/// The ground below the home station (Game/Station-Work.md, "The ground"; C-61). Its surface is the
/// body's own ground seen from above, with its fields where they lie: a read field glows with its ore
/// and its ice, the brighter the richer and dimmer as the reading ages, and an unread one is dark, a
/// dotted ring. On them stand the works and the foot, and dotted lines carry the power from the foot to
/// each works. In landscape the surface takes the middle of the screen and the sheet beside it holds
/// the rest; on a phone the sheet holds both. The head says the looks held and the power used and
/// held. A field tapped shows its reading and its age, its works and its run, and what can be done
/// there, each with what it costs and takes or why not; a works' next level is on its own sheet, which a button
/// here opens (D440). Every figure is the base model's (GroundView);
/// the sheet works none out.
class GroundSheet
{
public:
  void Open() noexcept
  {
    m_open = true;
    m_firstAction = 0;
  }
  void Close() noexcept
  {
    m_open = false;
  }
  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_open;
  }
  /// The field shown below the disc: the one tapped, else the foot's.
  [[nodiscard]] std::optional<std::int32_t> Field() const noexcept
  {
    return m_field;
  }
  void Select(std::int32_t _field) noexcept
  {
    m_field = _field;
    m_firstAction = 0;
  }

  /// The surface over _area, and its key beneath it; a field tapped there is selected.
  void ShowSurface(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const GroundView& _ground);
  /// The sheet over _area: its head, the surface when _withSurface, and the field selected.
  GroundSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const GroundView& _ground,
                         bool _withSurface);

private:
  /// The field selected, kept on the ground: the one tapped, else the foot's, else the first.
  void KeepField(const GroundView& _ground) noexcept;

  bool m_open = false;
  std::optional<std::int32_t> m_field;
  std::size_t m_firstAction = 0; // the first action shown, when they do not all fit
};

/// The head of the ground's sheet: "Looks 4 of 8 · 8 a day · Power 9 of 20", or, without an Array,
/// "No Array · Power 9 of 20".
[[nodiscard]] std::wstring GroundHeadText(const GroundView& _ground);

/// What a field's last reading says, and how old it is: "Ore rich · Ice poor · read 2 h ago", "Ore 124% ·
/// Ice 80% · read 10 min ago", or "Not read".
[[nodiscard]] std::wstring FieldReadingText(const GroundField& _field, CommonLogic::SimTime _now);

/// What stands on a field: "Mine 2 on site 3 · runs a day, to Tue 14:00 · draws 6", "Ice works,
/// queued", "The foot".
[[nodiscard]] std::wstring FieldWorksText(const GroundField& _field, const BaseSnapshot& _base);

/// An action's name, as its row says it: "Prospect", "Build a Mine", "Move the Mine on site 3 here",
/// "Move the foot here", "Run half a day".
[[nodiscard]] std::wstring GroundActionName(const GroundAction& _action);

/// What an action costs and takes, and what it draws once done: "40 materials · 6 h · draws 6",
/// "A look of the Array", "makes 70% of the rate · 12 h".
[[nodiscard]] std::wstring GroundActionText(const GroundAction& _action);

} // namespace GameApp
