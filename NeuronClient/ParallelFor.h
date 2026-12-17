#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <thread>
#include <vector>

namespace NeuronClient
{

/// Calls _work with each index below _count, on as many threads as the machine runs at once, the calling one among them,
/// and returns whether every call returned true; a call that throws counts as false. The calls share nothing but what
/// _work reaches, so each writes only what its index owns (ADR-081).
template <typename Fn> [[nodiscard]] bool ForEachInParallel(std::size_t _count, const Fn& _work)
{
  std::atomic<std::size_t> next = 0;
  std::atomic<bool> allMade = true;
  const auto drain = [&]
  {
    for (std::size_t at = next++; at < _count; at = next++)
    {
      try
      {
        if (!_work(at))
        {
          allMade = false;
        }
      }
      catch (...)
      {
        allMade = false;
      }
    }
  };
  const std::size_t threads = std::min<std::size_t>(_count, std::max(1u, std::thread::hardware_concurrency()));
  {
    std::vector<std::jthread> helpers;
    for (std::size_t helper = 1; helper < threads; ++helper)
    {
      helpers.emplace_back(drain);
    }
    drain();
  }
  return allMade;
}

} // namespace NeuronClient
