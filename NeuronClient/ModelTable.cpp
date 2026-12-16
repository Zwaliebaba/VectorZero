#include "pch.h"

#include "ModelTable.h"

#include <algorithm>

namespace NeuronClient
{

std::optional<std::size_t> ModelTable::Find(std::uint32_t _partId) const noexcept
{
  const auto found = std::ranges::find(parts, _partId, &ModelPart::partId);
  return found != parts.end() ? std::optional<std::size_t>{static_cast<std::size_t>(found - parts.begin())} : std::nullopt;
}

} // namespace NeuronClient
