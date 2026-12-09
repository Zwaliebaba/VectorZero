#pragma once

#include "WindowsHeaders.h"

#include <d3d12.h>

namespace NeuronClient
{

// PIX event markers (ADR-046). Each names a region of work so that a PIX timing capture or GPU
// capture shows it by name. They are compiled in where pix3.h turns them on, which in this tree is
// Debug only; in Release each one is a call into an empty inline function. pix3.h is included by
// PixMarkers.cpp alone, so nothing that uses these needs the package's include path.
//
// A name is a string literal with no '%' in it: PIX reads it as a format string with no arguments,
// and copies it when the event begins. A scope ends when it is destroyed, so scopes nest as blocks do.

/// A region of CPU work on the calling thread.
class CpuScope
{
public:
  explicit CpuScope(const char* _name) noexcept;
  ~CpuScope() noexcept;

  CpuScope(const CpuScope&) = delete;
  CpuScope& operator=(const CpuScope&) = delete;
  CpuScope(CpuScope&&) = delete;
  CpuScope& operator=(CpuScope&&) = delete;
};

/// A region of a command list: the commands recorded while it lives, shown grouped in a GPU capture.
/// A null command list marks nothing.
class GpuScope
{
public:
  GpuScope(ID3D12GraphicsCommandList* _commandList, const char* _name) noexcept;
  ~GpuScope() noexcept;

  GpuScope(const GpuScope&) = delete;
  GpuScope& operator=(const GpuScope&) = delete;
  GpuScope(GpuScope&&) = delete;
  GpuScope& operator=(GpuScope&&) = delete;

private:
  ID3D12GraphicsCommandList* m_commandList = nullptr;
};

/// A region of a command queue: what is submitted to it while it lives, such as an
/// ExecuteCommandLists or a Present. A null queue marks nothing.
class QueueScope
{
public:
  QueueScope(ID3D12CommandQueue* _queue, const char* _name) noexcept;
  ~QueueScope() noexcept;

  QueueScope(const QueueScope&) = delete;
  QueueScope& operator=(const QueueScope&) = delete;
  QueueScope(QueueScope&&) = delete;
  QueueScope& operator=(QueueScope&&) = delete;

private:
  ID3D12CommandQueue* m_queue = nullptr;
};

/// Reports _value under _name, a wide string literal, as a counter in a PIX timing capture.
void ReportCounter(const wchar_t* _name, float _value) noexcept;

} // namespace NeuronClient
