#pragma once

#include "BaseModel.h"
#include "Ui.h"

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

/// What the ground asks for on one frame.
struct GroundSheetResult
{
  bool close = false;
  std::optional<GroundChoice> act;      // an allowed action was tapped
  std::optional<std::uint32_t> upgrade; // the next level of the works on this site was asked for (D442)
  std::optional<std::uint32_t> works;   // the build under way on this site was tapped: the works' own sheet cancels it (D440)
};

/// The tiles of a field's card: what can be done there, each a sign and a word.
enum class GroundTile : std::uint8_t
{
  Upgrade,  // the next level of the works on it
  Look,     // spend a look of the Array
  Mine,     // build a Mine
  IceWorks, // build an Ice works
  Move,     // move a works here
  Foot      // move the foot here
};

/// The ground below the home station (Game/Station-Work.md, "The ground"; C-61, D442). It takes the whole screen below
/// the top bar: the body's own ground seen from straight above, with its fields where they lie. A read field is a soft
/// disc in the colour of the richer of its goods, rust for ore and cyan for ice, with pips for how rich each is; it
/// pales as the reading ages, and one not read is only a dotted edge. On them stand the works, each an icon whose ring
/// is its state and what is left of its run, and the foot, from which a thread of light carries the power to each works.
/// A field tapped is ringed and carries its card beside it, or below on a tall screen: its reading, its works' runs, and
/// a tile for each thing that can be done there. A run and a look are done at once; what costs goods or stops a works
/// says what it takes, or why it cannot be, and is done by the button beneath. A tap on bare ground, or Escape, puts the
/// card away. Every figure is the base model's (GroundView); this works none out.
class GroundSheet
{
public:
  /// Opens it with no field selected.
  void Open() noexcept
  {
    m_open = true;
    m_field.reset();
    m_tile.reset();
    m_moving.reset();
    m_card = {};
  }
  void Close() noexcept
  {
    m_open = false;
  }
  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_open;
  }
  /// The field whose card is shown, if one is.
  [[nodiscard]] std::optional<std::int32_t> Field() const noexcept
  {
    return m_field;
  }
  void Select(std::int32_t _field) noexcept;

  /// The ground over _area. _upgrade is the next level of the works on the field selected, where it has one to offer.
  GroundSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const GroundView& _ground,
                         const std::optional<SiteOffer>& _upgrade);

private:
  /// The ground over _area, its disc of fields _radius about _center; a field tapped there is selected.
  void ShowSurface(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, NeuronClient::Point _center, float _radius,
                   const BaseSnapshot& _base, const GroundView& _ground);
  /// The card of _field in _room: _clear from _beside, or along the bottom without one.
  void ShowCard(NeuronClient::Ui& _ui, const NeuronClient::Rect& _room, std::optional<NeuronClient::Point> _beside, float _clear,
                const BaseSnapshot& _base, const GroundField& _field, const std::optional<SiteOffer>& _upgrade, GroundSheetResult& _result);

  bool m_open = false;
  std::optional<std::int32_t> m_field;
  std::optional<GroundTile> m_tile;     // the tile tapped, which says what it takes
  std::optional<std::int32_t> m_moving; // Move, with several works to choose from: the site of the one chosen
  NeuronClient::Rect m_card;            // the card's place in the last frame
};

/// The ground's head: "Power 9 / 20 · Looks 4 / 8", or, without an Array, "Power 9 / 20 · No Array".
[[nodiscard]] std::wstring GroundHeadText(const GroundView& _ground);

/// What a field's last reading says, and how old it is: "Ore rich · Ice poor · read 2 h ago", "Ore 124% ·
/// Ice 80% · read 10 min ago", or "Not read".
[[nodiscard]] std::wstring FieldReadingText(const GroundField& _field, CommonLogic::SimTime _now);

/// How what stands on a field does: "Runs to Tue 14:00 · draws 6", "Queued · draws 6", "The foot stands here".
[[nodiscard]] std::wstring FieldWorksText(const GroundField& _field, const BaseSnapshot& _base);

/// An action's name, as its row says it: "Prospect", "Build a Mine", "Move the Mine on site 3 here",
/// "Move the foot here", "Run half a day".
[[nodiscard]] std::wstring GroundActionName(const GroundAction& _action);

/// What an action costs and takes, and what it draws once done: "40 materials · 6 h · draws 6",
/// "A look of the Array", "makes 70% of the rate · 12 h".
[[nodiscard]] std::wstring GroundActionText(const GroundAction& _action);

} // namespace GameApp
