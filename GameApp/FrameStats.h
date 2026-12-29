#pragma once

#include <cstddef>
#include <optional>

namespace GameApp
{

/// What the last frame cost, shown on the workbench and written to the debugger (MvpPlan S2.2).
struct FrameStats
{
  double cpuMilliseconds = 0.0;                        // building the interface and recording the frame
  std::optional<double> gpuMilliseconds;               // the GPU's own time for the frame, from timestamps
  std::optional<double> meshGpuMilliseconds;           // of a frame's mesh pass alone, the last read back (ADR-072)
  std::optional<double> skyGpuMilliseconds;            // of a frame's sky alone, the last read back (D446)
  std::optional<double> terrainGpuMilliseconds;        // of the planet surface's ground alone, the last read back (ADR-102)
  std::optional<double> terrainPictureGpuMilliseconds; // of the picture it is laid down from, on a frame that drew that
  std::size_t glyphs = 0;                              // glyph quads drawn
};

} // namespace GameApp
