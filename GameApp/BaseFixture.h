#pragma once

#include "BaseModel.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace GameApp
{

/// A stand-in for the base model of SA.1, so that the base view and the rail can be built and seen
/// before it lands (ADR-030). It holds one base at one of two moments and plays the provisional
/// tables of Overhaul.md 3.1 by SA.1's rules: one module of each kind per outpost, one level of a
/// module queued at a time, refusals in BuildRefusal's order, paid when queued from what lies above
/// the reserve, built by Command's crews in the order queued, and a build cancelled for all its cost
/// while it waits and half once under way (D126). No research gates anything: that is SA.2's. Every
/// figure it shows is computed from those tables; none is typed in for the picture. It is not the world, and it is never fed to a
/// real run: the base view shows it only behind --base or the developer page.
///
/// It goes when the view is wired to SA.1's messages.
class BaseFixture
{
public:
  enum class Moment : std::uint8_t
  {
    Start,  // D94: Command 1, Mine 1 and Ice works 1 on six sites, the stores of 3.1, at the run's start
    WeekOne // day 7 of a run played as the model's normal player would have it
  };

  explicit BaseFixture(Moment _moment);

  /// Moves the fixture's clock to _now, finishing every build due and filling the stores. The clock
  /// never runs backwards; an earlier _now is ignored.
  void AdvanceTo(CommonLogic::SimTime _now);

  [[nodiscard]] CommonLogic::SimTime Now() const noexcept
  {
    return m_now;
  }

  [[nodiscard]] BaseSnapshot Snapshot() const;
  [[nodiscard]] std::vector<SiteOffer> Offers(std::uint32_t _site) const;
  bool Enqueue(std::uint32_t _site, ModuleKind _kind);
  bool Cancel(ModuleKind _kind);

  /// The fixture's offers and enqueue as the base view reaches them. The fixture must outlive them.
  [[nodiscard]] BaseOrders Orders();

private:
  struct Entry
  {
    std::uint32_t site = 0;
    ModuleKind kind = ModuleKind::Command;
    std::int32_t level = 0;
    CommonLogic::SimDuration duration;
    ModuleCost paid;
    std::optional<CommonLogic::SimTime> done; // set once a crew takes it
  };

  [[nodiscard]] std::int32_t LevelOf(ModuleKind _kind) const noexcept;
  [[nodiscard]] std::int32_t ProjectedLevel(ModuleKind _kind) const noexcept;
  [[nodiscard]] std::uint32_t SiteCount() const noexcept;
  [[nodiscard]] std::int32_t SitesUsed() const noexcept;
  [[nodiscard]] std::int32_t Crews() const noexcept;
  [[nodiscard]] std::int32_t Slots() const noexcept;
  [[nodiscard]] std::int32_t StaffHoused() const noexcept;
  [[nodiscard]] std::int32_t StaffNeeded(std::optional<ModuleKind> _adding) const noexcept;
  [[nodiscard]] ModuleCost RefundOf(const Entry& _entry) const noexcept;
  [[nodiscard]] GoodReading Materials() const noexcept;
  [[nodiscard]] GoodReading Propellant() const noexcept;
  /// When each entry of the queue ends, the waiting ones as if nothing more were added.
  [[nodiscard]] std::vector<CommonLogic::SimTime> Schedule() const;
  [[nodiscard]] std::optional<CommonLogic::SimTime> NextEnd() const noexcept;
  [[nodiscard]] SiteOffer OfferFor(std::uint32_t _site, ModuleKind _module) const;
  void StartWaiting();
  void Settle(CommonLogic::SimTime _time); // brings the stores up to _time at the present rates
  void Finish(const Entry& _entry);
  [[nodiscard]] std::vector<RailItem> Rail() const;

  Moment m_moment;
  CommonLogic::SimTime m_now;
  CommonLogic::SimTime m_storesSince;
  std::vector<BaseSite> m_sites; // every site the base may ever have; Command decides how many are open
  std::vector<Entry> m_queue;
  std::int64_t m_materialsTenths = 0;
  std::int64_t m_propellantTenths = 0;
  std::vector<RailItem> m_news; // what has happened, newest last
};

} // namespace GameApp
