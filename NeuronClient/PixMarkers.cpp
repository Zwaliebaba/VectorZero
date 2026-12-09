#include "pch.h"

#include "WindowsHeaders.h"

#include <d3d12.h>
// Markers in every configuration and on both platforms, the owner's decision of 9 December 2026
// (ADR-046). Defined here, before the one include of pix3.h, so Debug and Release read alike and no
// project file defines it.
#define USE_PIX
#include <pix3.h>

#include "PixMarkers.h"

namespace NeuronClient
{

// The one translation unit that includes pix3.h (ADR-046). d3d12.h comes first: pix3.h declares its
// command-list and queue overloads only when d3d12.h has been seen. With USE_PIX defined above, every
// call below reaches WinPixEventRuntime.dll, in Debug and Release alike.

CpuScope::CpuScope(const char* _name) noexcept
{
  PIXBeginEvent(PIX_COLOR_DEFAULT, _name);
}

CpuScope::~CpuScope() noexcept
{
  PIXEndEvent();
}

GpuScope::GpuScope(ID3D12GraphicsCommandList* _commandList, const char* _name) noexcept
  : m_commandList(_commandList)
{
  if (m_commandList != nullptr)
  {
    PIXBeginEvent(m_commandList, PIX_COLOR_DEFAULT, _name);
  }
}

GpuScope::~GpuScope() noexcept
{
  if (m_commandList != nullptr)
  {
    PIXEndEvent(m_commandList);
  }
}

QueueScope::QueueScope(ID3D12CommandQueue* _queue, const char* _name) noexcept
  : m_queue(_queue)
{
  if (m_queue != nullptr)
  {
    PIXBeginEvent(m_queue, PIX_COLOR_DEFAULT, _name);
  }
}

QueueScope::~QueueScope() noexcept
{
  if (m_queue != nullptr)
  {
    PIXEndEvent(m_queue);
  }
}

void ReportCounter(const wchar_t* _name, float _value) noexcept
{
  PIXReportCounter(_name, _value);
}

} // namespace NeuronClient
