#pragma once

#include "ModelTable.h"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace NeuronClient
{

/// The plating's two files, in GameData/Textures, which Tools/StationModels/MakePlating.py draws (ADR-079, D457).
inline constexpr std::string_view PLATING_COLOR_FILE = "PlatingColor.png";
inline constexpr std::string_view PLATING_RELIEF_FILE = "PlatingRelief.png";

/// Reads the station's plating from _folder into _table, whose parts are the station's: its two images after the table's
/// own, and by StationPartPlating what each part's plain walls take of them. On a fault it returns what to tell the
/// player, naming the file, and _table is as it was.
[[nodiscard]] std::optional<std::string> LoadStationPlating(const std::filesystem::path& _folder, ModelTable& _table);

} // namespace NeuronClient
