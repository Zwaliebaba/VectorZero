#pragma once

#include "BaseModel.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace GameApp
{

// The interface's, the reports' and the alerts' cues (D329), played plain on the effects bus. Each fires from what the
// client already shows, never from the deterministic core: a control activated, a sheet opened or closed, an order sent,
// a card new to what the seat was told. Their sounds are WAV files the owner supplies in GameData\Audio, made until then by
// Tools/Sounds/MakePlaceholderSounds.py under the same names.

/// A control activated by a tap, a click or Enter: a button, a tab, a card, a mark of the world.
inline constexpr const wchar_t* PRESS_SOUND_FILE = L"UiPress.wav";
/// An order sent: the client queued it, as D331's stroke shows.
inline constexpr const wchar_t* ORDER_SOUND_FILE = L"OrderConfirmed.wav";
inline constexpr const wchar_t* PANEL_OPEN_SOUND_FILE = L"PanelOpen.wav";
inline constexpr const wchar_t* PANEL_CLOSE_SOUND_FILE = L"PanelClose.wav";
/// A new card of the log or of what requires attention: news, a decision, an offer, a request.
inline constexpr const wchar_t* REPORT_SOUND_FILE = L"Report.wav";
/// A new card of a threat: a raid to answer, an assault, a siege, a store losing its output.
inline constexpr const wchar_t* THREAT_SOUND_FILE = L"Threat.wav";

inline constexpr float CONTROL_CUE_VOLUME = 0.5f;
inline constexpr float ALERT_CUE_VOLUME = 0.8f;

/// The interface's cues, the most particular first: a frame plays one at most, the first that applies.
enum class ControlCue : std::uint8_t
{
  OrderConfirmed,
  PanelOpen,
  PanelClose,
  Press
};

/// The cues of what arrives: a frame plays one at most, a threat over a report.
enum class AlertCue : std::uint8_t
{
  Report,
  Threat
};

/// A card the seat was shown that a cue hears: the same card from one frame to the next has the same key.
struct CueCard
{
  std::uint64_t key = 0;
  bool threat = false;

  [[nodiscard]] friend bool operator==(const CueCard&, const CueCard&) noexcept = default;
};

/// Adds the cards of _items a cue hears: news, decisions and offers, and a threat of any section. A card in flight, coming
/// up or a hint plays nothing. Its key is its section and what it concerns, never a time read from the clock.
void AddCueCards(std::vector<CueCard>& _out, std::span<const RailItem> _items);
/// Adds a threat card for each store of _pool full while it still fills, losing its output (D127), at the outpost of _body.
void AddStoreCueCards(std::vector<CueCard>& _out, std::uint32_t _body, const PoolReading& _pool);

/// What one frame gives the cues.
struct CueFrame
{
  std::size_t activations = 0;  // Ui::Activations()
  std::size_t sheetsOpened = 0; // Ui::SheetsOpened()
  std::size_t sheetsClosed = 0; // Ui::SheetsClosed()
  bool orderSent = false;
  std::span<const CueCard> cards; // what the seat is shown now
  bool attending = true;          // the game has the player's attention (D329)
};

/// What one frame plays.
struct CuePlay
{
  std::optional<ControlCue> control;
  std::optional<AlertCue> alert;

  [[nodiscard]] friend bool operator==(const CuePlay&, const CuePlay&) noexcept = default;
};

/// Chooses each frame's cues. The first frame of a run only learns what is shown, so that a launch, a restore and its
/// catch-up play nothing; after it, a card not shown on the frame before is new. While attention is away nothing plays,
/// and on the first frame back one cue at most stands for all that arrived meanwhile: a threat if any of it was one.
class CueDirector
{
public:
  CuePlay Frame(const CueFrame& _frame);
  /// A new run: its first frame learns again what is shown.
  void Forget() noexcept;

private:
  std::vector<std::uint64_t> m_known;
  bool m_learned = false;
  std::optional<AlertCue> m_whileAway;
};

} // namespace GameApp
