#include "pch.h"

#include "Cues.h"

#include <algorithm>
#include <string_view>
#include <utility>

namespace GameApp
{

namespace
{

class KeyHash
{
public:
  void Mix(std::uint64_t _value) noexcept
  {
    for (int byte = 0; byte < 8; ++byte)
    {
      m_hash = (m_hash ^ ((_value >> (8 * byte)) & 0xFFu)) * PRIME;
    }
  }
  void Mix(std::wstring_view _text) noexcept
  {
    for (const wchar_t character : _text)
    {
      Mix(static_cast<std::uint64_t>(character));
    }
    Mix(0xFFFFu);
  }
  [[nodiscard]] std::uint64_t Value() const noexcept
  {
    return m_hash;
  }

private:
  static constexpr std::uint64_t PRIME = 1099511628211ULL;
  std::uint64_t m_hash = 14695981039346656037ULL;
};

[[nodiscard]] std::uint64_t KeyOf(const RailItem& _item) noexcept
{
  KeyHash hash;
  hash.Mix(static_cast<std::uint64_t>(_item.section));
  hash.Mix(static_cast<std::uint64_t>(_item.jump.kind));
  hash.Mix(_item.jump.index);
  hash.Mix(_item.jump.body.has_value() ? 1ULL + _item.jump.body->index : 0ULL);
  // A situation, an offer or a request is itself whatever its words say of it as it changes.
  if (_item.jump.kind == RailJump::Kind::Answer || _item.jump.kind == RailJump::Kind::Opportunity ||
      _item.jump.kind == RailJump::Kind::Request)
  {
    return hash.Value();
  }
  hash.Mix(_item.orderId.has_value() ? 1ULL + *_item.orderId : 0ULL);
  hash.Mix(_item.title);
  hash.Mix(_item.at.has_value() ? static_cast<std::uint64_t>(_item.at->InMilliseconds()) : 0ULL);
  return hash.Value();
}

} // namespace

void AddCueCards(std::vector<CueCard>& _out, std::span<const RailItem> _items)
{
  for (const RailItem& item : _items)
  {
    const bool heard = item.section == RailSection::News || item.section == RailSection::Decision || item.section == RailSection::Offer;
    if (heard || item.threat)
    {
      _out.push_back({KeyOf(item), item.threat});
    }
  }
}

void AddStoreCueCards(std::vector<CueCard>& _out, std::uint32_t _body, const PoolReading& _pool)
{
  // As the rail's warning reads it: full, and still filling (D127).
  const auto losing = [](const GoodReading& _good)
  { return _good.limitTenths > 0 && _good.amountTenths >= _good.limitTenths && _good.ratePerDayTenths > 0; };
  for (const auto& [good, slot] : {std::pair{&_pool.materials, 1ULL}, std::pair{&_pool.propellant, 2ULL}})
  {
    if (losing(*good))
    {
      KeyHash hash;
      hash.Mix(0x5354'4F52'4546'554CULL); // a store's loss, apart from every rail item
      hash.Mix(_body);
      hash.Mix(slot);
      _out.push_back({hash.Value(), true});
    }
  }
}

CuePlay CueDirector::Frame(const CueFrame& _frame)
{
  CuePlay play;
  std::optional<AlertCue> arrived;
  for (const CueCard& card : _frame.cards)
  {
    if (m_learned && std::ranges::find(m_known, card.key) == m_known.end())
    {
      arrived = card.threat ? AlertCue::Threat : arrived.value_or(AlertCue::Report);
    }
  }
  m_known.clear();
  for (const CueCard& card : _frame.cards)
  {
    m_known.push_back(card.key);
  }
  m_learned = true;

  if (!_frame.attending)
  {
    // Nothing is heard while away; what arrived waits for the return, as one cue.
    if (arrived.has_value())
    {
      m_whileAway = std::max(m_whileAway.value_or(AlertCue::Report), *arrived);
    }
    return play;
  }
  if (m_whileAway.has_value())
  {
    arrived = std::max(arrived.value_or(AlertCue::Report), *m_whileAway);
    m_whileAway.reset();
  }
  play.alert = arrived;
  if (_frame.orderSent)
  {
    play.control = ControlCue::OrderConfirmed;
  }
  // A control's sheet is drawn a frame or more after its press, which has clicked already: a sheet clicks only where a tap
  // or a key opens it at once, on no control (D438).
  else if (_frame.activations > 0 || (_frame.sheetsOpened > 0 && _frame.tappedOrKeyed))
  {
    play.control = ControlCue::Press;
  }
  return play;
}

void CueDirector::Forget() noexcept
{
  m_known.clear();
  m_learned = false;
  m_whileAway.reset();
}

} // namespace GameApp
