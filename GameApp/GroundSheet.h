#pragma once

#include "BaseModel.h"
#include "Ui.h"

#include <cstdint>
#include <optional>
#include <string>

namespace NeuronClient
{
struct ModelTable;
}

namespace GameApp
{

struct GroundAim;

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

/// The ground below the home station (Game/Station-Work.md, "The ground"; C-61, D442, ADR-102). It takes the whole screen
/// below the top bar: the body's own ground seen on a slant, with its fields where they lie. A read field is tinted in the
/// colour of the richer of its goods, rust for ore and cyan for ice, with pips for how rich each is; it pales as the reading
/// ages, and one not read is only a dashed edge. On them stand the works, with tags that say their state and what is left of
/// their runs, and the foot, from which a thread of light carries the power to each works. A wide screen has a side panel:
/// the card of the field picked, a row for each works and the foot, and how many fields are read. A tall one has the card
/// along the bottom. The card says a field's reading and its works' runs, with a tile for each thing that can be done there.
/// A run and a look are done at once; what costs goods or stops a works says what it takes, or why it cannot be, and is done
/// by the button beneath. A tap on bare ground, or Escape, puts the card away. Every figure is the base model's
/// (GroundView); this works none out.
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
  /// The works' and the foot's models are _table's.
  GroundSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const GroundView& _ground,
                         const std::optional<SiteOffer>& _upgrade, const NeuronClient::ModelTable* _table);

private:
  /// Where a field's card stands: along the foot of its room; beside a place in it, clear of that by so many pixels; or at the
  /// head of the side panel, on the panel's own plate.
  struct CardPlace
  {
    NeuronClient::Rect room;
    std::optional<NeuronClient::Point> beside;
    float clear = 0.0f;
    bool panel = false;
  };

  /// A field tapped on the ground is selected.
  void TouchFields(NeuronClient::Ui& _ui, const GroundAim& _aim, const GroundView& _ground);
  /// The side panel over _rail, with the card of _shown at its head where a field is picked.
  void ShowRail(NeuronClient::Ui& _ui, const NeuronClient::Rect& _rail, const BaseSnapshot& _base, const GroundView& _ground,
                const GroundField* _shown, const std::optional<SiteOffer>& _upgrade, GroundSheetResult& _result);
  void ShowCard(NeuronClient::Ui& _ui, const CardPlace& _place, const BaseSnapshot& _base, const GroundField& _field,
                const std::optional<SiteOffer>& _upgrade, GroundSheetResult& _result);

  bool m_open = false;
  std::optional<std::int32_t> m_field;
  std::optional<GroundTile> m_tile;     // the tile tapped, which says what it takes
  std::optional<std::int32_t> m_moving; // Move, with several works to choose from: the site of the one chosen
  NeuronClient::Rect m_card;            // the card's place in the last frame, or the side panel's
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
