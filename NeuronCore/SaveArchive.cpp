#include "pch.h"

#include "SaveArchive.h"

#include <bit>
#include <fstream>
#include <system_error>
#include <utility>

namespace NeuronCore
{

namespace
{

constexpr std::uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;
constexpr std::uint64_t FNV_PRIME = 1099511628211ULL;

} // namespace

SaveArchive::SaveArchive(bool _reading, std::vector<std::byte> _bytes) noexcept
  : m_bytes(std::move(_bytes)),
    m_reading(_reading)
{
}

SaveArchive SaveArchive::ForWriting()
{
  return SaveArchive(false, {});
}

SaveArchive SaveArchive::ForReading(std::vector<std::byte> _bytes)
{
  return SaveArchive(true, std::move(_bytes));
}

void SaveArchive::Value(double& _value)
{
  auto bits = std::bit_cast<std::uint64_t>(_value);
  Value(bits);
  if (m_reading && m_good)
  {
    _value = std::bit_cast<double>(bits);
  }
}

void SaveArchive::Value(std::string& _value)
{
  auto length = static_cast<std::uint32_t>(_value.size());
  Value(length);
  if (!m_reading)
  {
    for (const char character : _value)
    {
      m_bytes.push_back(static_cast<std::byte>(character));
    }
    return;
  }

  if (!m_good || length > m_bytes.size() - m_cursor)
  {
    Fail();
    return;
  }
  _value.assign(reinterpret_cast<const char*>(m_bytes.data() + m_cursor), length);
  m_cursor += length;
}

void SaveArchive::Count(std::uint64_t& _count, std::size_t _minimumBytesEach)
{
  Value(_count);
  if (!m_reading || !m_good)
  {
    return;
  }

  const std::size_t remaining = m_bytes.size() - m_cursor;
  const std::size_t each = _minimumBytesEach == 0 ? 1 : _minimumBytesEach;
  if (_count > remaining / each)
  {
    Fail();
  }
}

void SaveArchive::Expect(std::uint32_t _value)
{
  std::uint32_t found = _value;
  Value(found);
  if (m_reading && found != _value)
  {
    Fail();
  }
}

std::uint64_t SaveArchive::ContentHash() const noexcept
{
  std::uint64_t hash = FNV_OFFSET_BASIS;
  for (const std::byte value : m_bytes)
  {
    hash ^= static_cast<std::uint64_t>(value);
    hash *= FNV_PRIME;
  }
  return hash;
}

bool SaveArchive::WriteToFile(const std::filesystem::path& _path) const
{
  std::filesystem::path temporary = _path;
  temporary += L".tmp";

  {
    std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
    if (!file)
    {
      return false;
    }
    file.write(reinterpret_cast<const char*>(m_bytes.data()), static_cast<std::streamsize>(m_bytes.size()));
    file.close();
    if (!file)
    {
      return false;
    }
  }

  std::error_code error;
  std::filesystem::rename(temporary, _path, error);
  return !error;
}

std::optional<SaveArchive> SaveArchive::ReadFromFile(const std::filesystem::path& _path)
{
  std::error_code error;
  const std::uintmax_t size = std::filesystem::file_size(_path, error);
  if (error)
  {
    return std::nullopt;
  }

  std::vector<std::byte> bytes(static_cast<std::size_t>(size));
  std::ifstream file(_path, std::ios::binary);
  if (!file)
  {
    return std::nullopt;
  }
  file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  if (file.gcount() != static_cast<std::streamsize>(bytes.size()))
  {
    return std::nullopt;
  }
  return ForReading(std::move(bytes));
}

void SaveArchive::WriteLittleEndian(std::uint64_t _value, std::size_t _byteCount)
{
  for (std::size_t index = 0; index < _byteCount; ++index)
  {
    m_bytes.push_back(static_cast<std::byte>((_value >> (8u * index)) & 0xFFu));
  }
}

bool SaveArchive::ReadLittleEndian(std::uint64_t& _value, std::size_t _byteCount) noexcept
{
  if (!m_good || _byteCount > m_bytes.size() - m_cursor)
  {
    m_good = false;
    return false;
  }

  std::uint64_t value = 0;
  for (std::size_t index = 0; index < _byteCount; ++index)
  {
    value |= static_cast<std::uint64_t>(m_bytes[m_cursor + index]) << (8u * index);
  }
  m_cursor += _byteCount;
  _value = value;
  return true;
}

} // namespace NeuronCore
