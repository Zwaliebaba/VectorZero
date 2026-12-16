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

const ModelAttach* ModelTable::FindAttach(std::uint32_t _partId, std::string_view _name) const noexcept
{
  const auto found =
    std::ranges::find_if(attaches, [&](const ModelAttach& _attach) { return _attach.partId == _partId && _attach.name == _name; });
  return found != attaches.end() ? &*found : nullptr;
}

} // namespace NeuronClient
