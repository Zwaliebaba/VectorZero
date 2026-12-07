#pragma once

#include "BaseFeed.h"
#include "BaseModel.h"
#include "OutpostReport.h"
#include "Pool.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace GameApp
{

/// A stand-in for an outpost in a run, so that the base view can be opened before SA.4's scenario
/// places one (ADR-030, ADR-034). It holds one outpost at one of two moments and keeps it by the rules
/// both halves share: CommonLogic's tables and RefusalFor, D126's refunds and D127's limits. It
/// writes the same OutpostReport the server sends, and the base view reads it through the same
/// BaseFeed, so the fixture and the real path differ only in where the report comes from. It is not
/// the world, and it is never fed to a real run: the base view shows it behind --base or the
/// developer page while the seat has no outpost.
///
/// It goes when SA.4 places an outpost in the run.
class BaseFixture
{
public:
  enum class Moment : std::uint8_t
  {
    Start,  // D94 and D128: Command 1, Mine 1 and Ice works 1 on six sites, at the run's start
    WeekOne // day 3 at 19:00, the evening the raider scout is sighted (D122)
  };

  explicit BaseFixture(Moment _moment);

  /// Moves the fixture's clock to _now, finishing every build due. The clock never runs backwards.
  void AdvanceTo(CommonLogic::SimTime _now);

  [[nodiscard]] CommonLogic::SimTime Now() const noexcept
  {
    return m_now;
  }

  /// The outpost's report as the server would send it now.
  [[nodiscard]] CommonLogic::OutpostReport Report() const;

  [[nodiscard]] BaseSnapshot Snapshot() const;
  [[nodiscard]] std::vector<SiteOffer> Offers(std::uint32_t _site) const;
  bool Enqueue(std::uint32_t _site, ModuleKind _kind);
  bool Cancel(ModuleKind _kind);

  /// The fixture's offers, enqueue and cancel as the base view reaches them. The fixture must outlive them.
  [[nodiscard]] BaseOrders Orders();

private:
  struct Build
  {
    ModuleKind kind = ModuleKind::Command;
    std::int32_t level = 0;
    std::optional<CommonLogic::SimTime> done; // set once a crew takes it
  };

  [[nodiscard]] CommonLogic::OutpostState State() const;
  [[nodiscard]] CommonLogic::StoreLimits Limits(CommonLogic::Resource _resource) const noexcept;
  void UpdateStores(); // the stores' rates and limits, from the modules as they stand, from now on
  void StartWaiting();
  void Finish(const Build& _build);
  void Publish(); // hands the feed the report as it stands now

  Moment m_moment;
  CommonLogic::SimTime m_now;
  CommonLogic::ModuleLevels m_levels{};
  CommonLogic::ModuleSites m_sites{};
  std::vector<Build> m_queue;
  CommonLogic::Pool m_materials;
  CommonLogic::Pool m_propellant;
  BaseFeed m_feed;
  std::vector<RailItem> m_story; // what the fixture's moment has already seen: the scout, the survey
};

} // namespace GameApp
