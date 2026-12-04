#include "pch.h"

#include "QuicApi.h"

namespace NeuronCore
{

QuicApi::~QuicApi() noexcept
{
  Close();
}

bool QuicApi::Open() noexcept
{
  if (m_table != nullptr)
  {
    return true;
  }

  const QUIC_API_TABLE* table = nullptr;
  m_lastStatus = MsQuicOpen2(&table);
  if (QUIC_FAILED(m_lastStatus))
  {
    return false;
  }

  m_table = table;
  return true;
}

void QuicApi::Close() noexcept
{
  if (m_table == nullptr)
  {
    return;
  }

  MsQuicClose(m_table);
  m_table = nullptr;
}

} // namespace NeuronCore
