#pragma once

#include "WindowsHeaders.h"

#include <msquic.h>

namespace NeuronCore
{

/// The MsQuic function table for this process. Every QUIC connection the game makes, client or
/// server, goes through it (ADR-003). It is opened once, by whoever owns this object, and closed
/// when that owner goes away.
class QuicApi
{
public:
  QuicApi() noexcept = default;
  ~QuicApi() noexcept;

  QuicApi(const QuicApi&) = delete;
  QuicApi& operator=(const QuicApi&) = delete;
  QuicApi(QuicApi&&) = delete;
  QuicApi& operator=(QuicApi&&) = delete;

  /// Opens the table. Returns false, and stays closed, when msquic.dll is missing or refuses; the
  /// reason is then in LastStatus(). Opening an open table does nothing and returns true.
  [[nodiscard]] bool Open() noexcept;

  /// Closes the table. Closing a closed table does nothing.
  void Close() noexcept;

  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_table != nullptr;
  }
  [[nodiscard]] const QUIC_API_TABLE* Table() const noexcept
  {
    return m_table;
  }
  [[nodiscard]] QUIC_STATUS LastStatus() const noexcept
  {
    return m_lastStatus;
  }

private:
  const QUIC_API_TABLE* m_table = nullptr;
  QUIC_STATUS m_lastStatus = QUIC_STATUS_SUCCESS;
};

} // namespace NeuronCore
