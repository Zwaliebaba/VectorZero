#include "pch.h"

#include "Briefing.h"

#include "Catalogue.h"
#include "Desk.h"
#include "Ledger.h"
#include "Order.h"
#include "Track.h"
#include "Tuning.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace CommonLogic
{

namespace
{

/// Orders cards with a moment by it, the earliest first, and those without last, keeping the order
/// they were given in otherwise.
void SortByDecideBy(std::vector<BriefingCard>& _cards)
{
  std::ranges::stable_sort(_cards,
                           [](const BriefingCard& _a, const BriefingCard& _b)
                           {
                             if (_a.decideBy.has_value() != _b.decideBy.has_value())
                             {
                               return _a.decideBy.has_value();
                             }
                             return _a.decideBy < _b.decideBy;
                           });
}

/// The governor of _region among the inputs' regions.
[[nodiscard]] std::optional<BodyId> GovernorOf(const DeskInputs& _inputs, PlaceId _region)
{
  for (const DeskRegion& region : _inputs.regions)
  {
    if (region.region == _region)
    {
      return region.governor;
    }
  }
  return std::nullopt;
}

/// A card for one situation that needs the player or is theirs to change.
[[nodiscard]] BriefingCard DecisionCard(BriefingGroup _group, PlaceId _region, std::size_t _reading, std::optional<SimTime> _actBy,
                                        bool _estimated, std::optional<SimTime> _decideBy)
{
  BriefingCard card;
  card.group = _group;
  card.kind = CardKind::Situation;
  card.region = _region;
  card.situations.push_back(_reading);
  card.actBy = _actBy;
  card.actByEstimated = _estimated;
  card.decideBy = _decideBy;
  return card;
}

[[nodiscard]] bool Earlier(const std::optional<SimTime>& _a, const std::optional<SimTime>& _b) noexcept
{
  return _a.has_value() && (!_b.has_value() || *_a < *_b);
}

/// Folds the open "unknown contact inbound" cards of one region and one contact into one raid card,
/// which takes in the region's "settlement threatened" situations about the same places raised at
/// the same moment (UIDesignSystem.md 6.7 and 6.2). Cards it takes in are removed from _cards and _handled.
void FoldRaids(const PlaceView& _view, std::vector<BriefingCard>& _cards, std::vector<BriefingCard>& _handled)
{
  const std::span<const SituationReading> readings = _view.Situations();
  const auto inbound = [&](const BriefingCard& _card)
  {
    if (_card.kind != CardKind::Situation || _card.situations.size() != 1)
    {
      return false;
    }
    const Situation& situation = readings[_card.situations.front()].report.situation;
    return situation.about.kind == SituationKind::UnknownContactInbound && situation.contact.has_value();
  };

  std::map<std::size_t, std::optional<SimTime>> actByOf; // each folded situation's own act-by, to order a raid's places
  std::vector<BriefingCard> raids;
  std::map<std::pair<std::uint16_t, std::uint16_t>, std::size_t> raidOf; // (region, contact) to its index in raids
  std::vector<BriefingCard> rest;
  for (BriefingCard& card : _cards)
  {
    if (!inbound(card))
    {
      rest.push_back(std::move(card));
      continue;
    }
    const Situation& situation = readings[card.situations.front()].report.situation;
    if (!situation.contact.has_value())
    {
      rest.push_back(std::move(card)); // inbound() has already said it has one
      continue;
    }
    actByOf[card.situations.front()] = card.actBy;
    const auto key = std::make_pair(card.region.index, situation.contact->index);
    const auto found = raidOf.find(key);
    if (found == raidOf.end())
    {
      card.kind = CardKind::Raid;
      card.contact = situation.contact;
      raidOf.emplace(key, raids.size());
      raids.push_back(std::move(card));
      continue;
    }
    BriefingCard& raid = raids[found->second];
    raid.situations.push_back(card.situations.front());
    if (card.group == BriefingGroup::NeedsYou)
    {
      raid.group = BriefingGroup::NeedsYou;
    }
    if (Earlier(card.actBy, raid.actBy))
    {
      raid.actBy = card.actBy;
      raid.actByEstimated = card.actByEstimated;
    }
    if (Earlier(card.decideBy, raid.decideBy))
    {
      raid.decideBy = card.decideBy;
    }
  }

  // Each raid's places by when standing orders act there, and its help.
  for (BriefingCard& raid : raids)
  {
    std::ranges::stable_sort(raid.situations, [&](std::size_t _a, std::size_t _b) { return Earlier(actByOf[_a], actByOf[_b]); });
    const auto helps = [&](const BriefingCard& _card)
    {
      if (_card.kind != CardKind::Situation || _card.situations.size() != 1 || _card.region != raid.region)
      {
        return false;
      }
      const Situation& help = readings[_card.situations.front()].report.situation;
      if (help.about.kind != SituationKind::SettlementThreatened || help.ended.has_value())
      {
        return false;
      }
      return std::ranges::any_of(raid.situations,
                                 [&](std::size_t _member)
                                 {
                                   const Situation& member = readings[_member].report.situation;
                                   return member.about.subject == help.about.subject && member.opened == help.opened;
                                 });
    };
    for (std::vector<BriefingCard>* list : {&rest, &_handled})
    {
      for (const BriefingCard& card : *list)
      {
        if (helps(card))
        {
          raid.help.push_back(card.situations.front());
        }
      }
      std::erase_if(*list, helps);
    }
    std::ranges::sort(raid.help);
  }

  _cards = std::move(rest);
  _cards.insert(_cards.end(), std::make_move_iterator(raids.begin()), std::make_move_iterator(raids.end()));
}

/// Folds the "Handled for you" cards of each raid that is over into one card (UIDesignSystem.md 6.2). A
/// raid is one story (D163): once every inbound situation of its contact has ended, a siege it laid at
/// one of its places carries it on. The siege's card stands for the raid, and names its contact; the
/// raid's ended arrivals are held back, and it is over only when the siege ends. A raider that reached
/// its last place, or that a shadow named on its way there, holds it back too, until the place's word
/// from after that is heard (A-15).
void FoldRaidsOver(const PlaceView& _view, const StarSystem& _system, SimTime _now, std::vector<BriefingCard>& _decisions,
                   std::vector<BriefingCard>& _handled)
{
  const std::span<const SituationReading> readings = _view.Situations();
  const auto situationOf = [&](const BriefingCard& _card) -> const SituationReading*
  { return _card.kind == CardKind::Situation && _card.situations.size() == 1 ? &readings[_card.situations.front()] : nullptr; };

  // The raids among the cards: each region and contact of an inbound situation, once.
  std::vector<std::pair<PlaceId, ForceId>> raids;
  for (const BriefingCard& card : _handled)
  {
    const SituationReading* reading = situationOf(card);
    if (reading == nullptr || reading->report.situation.about.kind != SituationKind::UnknownContactInbound)
    {
      continue;
    }
    const std::optional<ForceId>& contact = reading->report.situation.contact;
    if (contact.has_value() && std::ranges::find(raids, std::make_pair(reading->report.region, *contact)) == raids.end())
    {
      raids.emplace_back(reading->report.region, *contact);
    }
  }

  for (const auto& raid : raids)
  {
    const PlaceId region = raid.first;
    const ForceId contact = raid.second;
    // Over when every inbound situation the contact raised in the region has ended, wherever it is.
    std::vector<std::uint32_t> places;
    std::optional<SimTime> first;
    std::optional<SimTime> last;
    bool over = true;
    for (const SituationReading& reading : readings)
    {
      const Situation& situation = reading.report.situation;
      if (reading.report.region != region || situation.about.kind != SituationKind::UnknownContactInbound || situation.contact != contact)
      {
        continue;
      }
      if (!situation.ended.has_value())
      {
        over = false;
        break;
      }
      places.push_back(situation.about.subject);
      first = first.has_value() ? std::min(*first, situation.opened) : situation.opened;
      last = last.has_value() ? std::max(*last, *situation.ended) : *situation.ended;
    }
    if (!over || !first.has_value() || !last.has_value())
    {
      continue;
    }

    // Its arrivals are held back, while the raid waits for a siege's end or a place's word.
    const auto holdBack = [&]()
    {
      std::erase_if(_handled,
                    [&](const BriefingCard& _card)
                    {
                      const SituationReading* reading = situationOf(_card);
                      return reading != nullptr && reading->report.region == region &&
                             reading->report.situation.about.kind == SituationKind::UnknownContactInbound &&
                             reading->report.situation.contact == contact;
                    });
    };

    // A-15: the inbound situation that ended last, and why, as the seat knows it. A contact a shadow
    // named is followed on the seat's own track until it arrives, turns away or is lost. One that
    // arrived has the last word from its place: until the place's word from after the arrival is
    // heard, the raid is not over.
    std::optional<std::size_t> lastInbound;
    for (std::size_t index = 0; index < readings.size(); ++index)
    {
      const SituationReading& reading = readings[index];
      const Situation& situation = reading.report.situation;
      if (reading.report.region == region && situation.about.kind == SituationKind::UnknownContactInbound && situation.contact == contact &&
          situation.ended == last)
      {
        if (!lastInbound.has_value() || situation.endedBecause == SituationEnd::Arrived)
        {
          lastInbound = index;
        }
      }
    }
    SituationEnd because = SituationEnd::Unrecorded;
    const SettlementReading* word = nullptr;
    if (lastInbound.has_value())
    {
      const Situation& situation = readings[*lastInbound].report.situation;
      const BodyId place{static_cast<std::uint16_t>(situation.about.subject)};
      because = situation.endedBecause;
      if (because == SituationEnd::Identified)
      {
        const Track* track = _view.Find(contact);
        const std::optional<SituationEnd> seen = track == nullptr ? std::optional<SituationEnd>(SituationEnd::Lost)
                                                                  : NotInboundBecause(*track, _now, _system, place, _view.Cover());
        if (!seen.has_value())
        {
          holdBack();
          continue;
        }
        because = *seen;
      }
      if (because == SituationEnd::Arrived)
      {
        // The word that ends it says the raiders have gone, or that they lay siege.
        word = _view.FindSettlement(place);
        const bool there = word != nullptr && std::ranges::binary_search(word->report.contacts, contact);
        if (word == nullptr || (word->report.at < *situation.ended && !there) || (there && !word->report.siegeSince.has_value()))
        {
          holdBack();
          continue;
        }
        last = std::max(*last, word->report.at);
      }
    }

    // A siege standing at one of its places when it arrived, laid by it or joined: the raid goes on
    // until it ends (D163).
    std::vector<std::size_t> sieges;
    std::vector<std::size_t> endedSieges;
    std::optional<SimTime> siegeEnded;
    for (std::size_t index = 0; index < readings.size(); ++index)
    {
      const SituationReading& reading = readings[index];
      const Situation& situation = reading.report.situation;
      if (reading.report.region == region && situation.about.kind == SituationKind::SettlementUnderAssault &&
          std::ranges::find(places, situation.about.subject) != places.end() && situation.opened <= *last &&
          (!situation.ended.has_value() || *situation.ended >= *last))
      {
        if (situation.ended.has_value())
        {
          siegeEnded = siegeEnded.has_value() ? std::max(*siegeEnded, *situation.ended) : *situation.ended;
          endedSieges.push_back(index);
        }
        else
        {
          sieges.push_back(index);
        }
      }
    }
    if (word != nullptr && word->report.siegeSince.has_value() && sieges.empty() && endedSieges.empty())
    {
      // The place's word tells of a siege its governor has not yet reported as a situation.
      holdBack();
      continue;
    }
    if (!sieges.empty())
    {
      const auto ofSiege = [&](const BriefingCard& _card)
      {
        return _card.kind == CardKind::Situation && _card.situations.size() == 1 &&
               std::ranges::find(sieges, _card.situations.front()) != sieges.end();
      };
      // The siege's card carries the raid on, wherever it stands; what came before it waits for the end.
      for (std::vector<BriefingCard>* list : {&_decisions, &_handled})
      {
        for (BriefingCard& card : *list)
        {
          if (ofSiege(card))
          {
            card.contact = contact;
          }
        }
      }
      holdBack();
      continue;
    }
    if (siegeEnded.has_value())
    {
      last = std::max(*last, *siegeEnded);
    }

    const auto member = [&](const BriefingCard& _card)
    {
      const SituationReading* reading = situationOf(_card);
      if (reading == nullptr || reading->report.region != region)
      {
        return false;
      }
      const Situation& situation = reading->report.situation;
      switch (situation.about.kind)
      {
      case SituationKind::UnknownContactInbound:
        return situation.contact == contact;
      case SituationKind::SettlementThreatened:
      case SituationKind::SettlementUnderAssault:
        return std::ranges::find(places, situation.about.subject) != places.end() && situation.opened >= *first &&
               situation.opened <= *last;
      case SituationKind::ConvoyThreatened:
      case SituationKind::SupplyLow:
        break;
      }
      return false;
    };
    // D167: a siege that ended with a sack at home, the raiders gone with what they took. And, as the
    // owner answered on 14 December 2026, a settlement of the raid fallen or scuttled while it went on,
    // whether or not the raid went on from there. Either is the end of the raid's story, so its last
    // transmission is told on the raid's card, not its own.
    std::optional<std::size_t> sack;
    const std::span<const LastTransmissionReading> transmissions = _view.LastTransmissions();
    for (std::size_t index = 0; index < transmissions.size(); ++index)
    {
      const LastTransmission& transmission = transmissions[index].transmission;
      const bool atPlace = std::ranges::find(places, static_cast<std::uint32_t>(transmission.settlement.index)) != places.end();
      const bool sacked = transmission.plundered && siegeEnded.has_value() && transmission.fell == *siegeEnded;
      const bool lost = !transmission.plundered && transmission.fell >= *first && transmission.fell <= *last;
      if (atPlace && (sacked || lost))
      {
        sack = index;
      }
    }
    if (sack.has_value())
    {
      std::erase_if(_handled, [&sack](const BriefingCard& _card)
                    { return _card.kind == CardKind::LastTransmission && _card.lastTransmission == *sack; });
    }
    const auto firstMember = std::ranges::find_if(_handled, member);
    if (firstMember == _handled.end())
    {
      continue;
    }
    BriefingCard folded;
    folded.group = BriefingGroup::HandledForYou;
    folded.kind = CardKind::RaidOver;
    folded.region = region;
    folded.contact = contact;
    folded.ended = last;
    folded.lastInbound = lastInbound;
    folded.endedBecause = because;
    if (word != nullptr)
    {
      folded.placeWord = word->report.at;
      folded.fought = word->report.fought;
    }
    if (sack.has_value())
    {
      folded.sacked = transmissions[*sack].transmission.plundered;
      folded.lost = !folded.sacked;
      folded.lastTransmission = *sack;
    }
    for (const BriefingCard& card : _handled)
    {
      if (member(card))
      {
        folded.situations.push_back(card.situations.front());
      }
    }
    // The sieges that carried it are part of its story, laid by it or joined.
    folded.situations.insert(folded.situations.end(), endedSieges.begin(), endedSieges.end());
    std::ranges::sort(folded.situations);
    const auto [repeats, end] = std::ranges::unique(folded.situations);
    folded.situations.erase(repeats, end);
    const auto at = static_cast<std::ptrdiff_t>(firstMember - _handled.begin());
    std::erase_if(_handled, member);

    // Two raids that one siege carried end together: one story, and one card (D163, D167).
    const auto shares = [&](const BriefingCard& _card)
    {
      return _card.kind == CardKind::RaidOver && _card.region == region &&
             std::ranges::any_of(endedSieges,
                                 [&_card](std::size_t _siege) { return std::ranges::binary_search(_card.situations, _siege); });
    };
    if (const auto together = std::ranges::find_if(_handled, shares); together != _handled.end())
    {
      together->situations.insert(together->situations.end(), folded.situations.begin(), folded.situations.end());
      std::ranges::sort(together->situations);
      const auto [again, tail] = std::ranges::unique(together->situations);
      together->situations.erase(again, tail);
      together->ended = std::max(together->ended.value_or(*last), *last);
      if (folded.sacked || folded.lost)
      {
        together->sacked = folded.sacked;
        together->lost = folded.lost;
        together->lastTransmission = folded.lastTransmission;
      }
      continue;
    }
    _handled.insert(_handled.begin() + std::min(at, static_cast<std::ptrdiff_t>(_handled.size())), std::move(folded));
  }
}

} // namespace

std::optional<ActBy> ActByOf(const PlaceView& _view, const Situation& _situation, const StarSystem& _system)
{
  if (_situation.actBy.has_value())
  {
    return ActBy{*_situation.actBy, false};
  }
  if (IsAboutSettlement(_situation.about.kind))
  {
    return ActBy{EstimatedActBy(_situation, ArrivalBoundOf(_view, _situation, _system).at), true};
  }
  return std::nullopt;
}

std::size_t Briefing::CountOf(BriefingGroup _group) const noexcept
{
  return static_cast<std::size_t>(std::ranges::count(cards, _group, &BriefingCard::group));
}

Briefing ReadBriefing(const PlaceView& _view, const StarSystem& _system, const DeskInputs& _inputs)
{
  const Desk desk = ReadDesk(_view, _system, _inputs);
  const std::span<const SituationReading> readings = _view.Situations();

  std::vector<BriefingCard> decisions; // Needs you and Yours to change, before the raids are folded
  std::vector<BriefingCard> motion;
  std::vector<BriefingCard> handled;
  std::vector<BriefingCard> worth;
  for (const DeskEntry& entry : desk.entries)
  {
    if (const auto* line = std::get_if<MotionLine>(&entry); line != nullptr)
    {
      BriefingCard card;
      card.group = BriefingGroup::InMotion;
      card.kind = CardKind::Operation;
      card.order = line->item.operation;
      card.due = line->item.due;
      card.overdue = line->overdue;
      motion.push_back(card);
    }
    else if (const auto* decision = std::get_if<DecisionLine>(&entry); decision != nullptr)
    {
      decisions.push_back(DecisionCard(BriefingGroup::NeedsYou, decision->region, decision->reading, decision->actBy,
                                       decision->actByEstimated, decision->leaveBy));
    }
    else if (const auto* region = std::get_if<RegionLine>(&entry); region != nullptr)
    {
      const std::optional<BodyId> governor = GovernorOf(_inputs, region->region);
      for (const RegionReport& report : region->reports)
      {
        if (report.kind == RegionReportKind::AnswerSent)
        {
          continue; // its order is in motion
        }
        if (report.kind == RegionReportKind::LastTransmission)
        {
          BriefingCard card;
          card.group = BriefingGroup::HandledForYou;
          card.kind = CardKind::LastTransmission;
          card.region = region->region;
          card.report = report.kind;
          card.lastTransmission = report.reading;
          handled.push_back(card);
          continue;
        }
        if (report.kind == RegionReportKind::ShortWindow && governor.has_value())
        {
          // Too short to wait for the player, and still the player's to change while a change sent
          // now lands before standing orders act (UIDesignSystem.md 6.2).
          const Situation& situation = readings[report.reading].report.situation;
          const std::optional<ActBy> actBy = ActByOf(_view, situation, _system);
          const SeatLink link{_inputs.seat, *governor, _inputs.delayScaleHundredths};
          if (actBy.has_value() && link.Lands(_system, _inputs.now) < actBy->at)
          {
            decisions.push_back(DecisionCard(BriefingGroup::YoursToChange, region->region, report.reading, actBy->at, actBy->estimated,
                                             link.LeaveBy(_system, actBy->at)));
            continue;
          }
        }
        BriefingCard card = DecisionCard(BriefingGroup::HandledForYou, region->region, report.reading, std::nullopt, false, std::nullopt);
        card.report = report.kind;
        handled.push_back(card);
      }
    }
    else if (const auto* opportunity = std::get_if<OpportunityLine>(&entry); opportunity != nullptr)
    {
      BriefingCard card;
      card.group = BriefingGroup::WorthALook;
      card.kind = CardKind::Opportunity;
      card.order = opportunity->opportunity.operation;
      worth.push_back(card);
    }
  }

  // Orders in flight that are not operations: in motion until their result is heard.
  for (const OrderRecord& record : _view.Orders())
  {
    if (record.order.kind == OrderKind::Operation || record.lapsed || record.resultKnown.has_value())
    {
      continue;
    }
    BriefingCard card;
    card.group = BriefingGroup::InMotion;
    card.kind = CardKind::Order;
    card.region = record.order.recipient;
    card.order = record.order.id;
    card.due = record.drafted.resultKnown;
    motion.push_back(card);
  }

  FoldRaids(_view, decisions, handled);
  FoldRaidsOver(_view, _system, _inputs.now, decisions, handled);

  std::vector<BriefingCard> needsYou;
  std::vector<BriefingCard> yoursToChange;
  for (BriefingCard& card : decisions)
  {
    (card.group == BriefingGroup::NeedsYou ? needsYou : yoursToChange).push_back(std::move(card));
  }
  SortByDecideBy(needsYou);
  SortByDecideBy(yoursToChange);

  Briefing briefing;
  for (std::vector<BriefingCard>* group : {&needsYou, &yoursToChange, &motion, &handled, &worth})
  {
    briefing.cards.insert(briefing.cards.end(), std::make_move_iterator(group->begin()), std::make_move_iterator(group->end()));
  }
  briefing.nextNews = NextNews(_view, briefing.cards, _inputs.now);
  return briefing;
}

std::optional<SimTime> NextNews(const PlaceView& _view, const std::vector<BriefingCard>& _cards, SimTime _now)
{
  std::optional<SimTime> next;
  const auto consider = [&](SimTime _moment)
  {
    if (_moment > _now && (!next.has_value() || _moment < *next))
    {
      next = _moment;
    }
  };
  for (const InMotion& motion : OperationsInMotion(_view))
  {
    if (motion.due.has_value())
    {
      consider(*motion.due);
    }
  }
  for (const OrderRecord& record : _view.Orders())
  {
    if (record.order.kind == OrderKind::Operation || record.lapsed)
    {
      continue;
    }
    if (!record.acknowledged.has_value())
    {
      consider(record.drafted.acknowledged);
    }
    if (!record.resultKnown.has_value())
    {
      consider(record.drafted.resultKnown);
    }
  }
  for (const BriefingCard& card : _cards)
  {
    if (card.group == BriefingGroup::NeedsYou && card.decideBy.has_value())
    {
      consider(*card.decideBy);
    }
  }
  return next;
}

} // namespace CommonLogic
