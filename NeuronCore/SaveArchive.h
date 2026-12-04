#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

namespace NeuronCore
{

/// A binary archive that is written and read by the same code. A type that is saved has one
/// Serialize(SaveArchive&) member which calls Value() on each of its fields in order: on an archive
/// made by ForWriting() that appends them, on one made by ForReading() it reads them back into the
/// same fields. Saving and loading cannot drift apart, because there is only one list.
///
/// Every value is little-endian at its declared width, whatever the machine, and a double is its
/// IEEE-754 bits. A read past the end, or a value a reader rejects, fails the archive: IsGood()
/// turns false, every later read leaves its field alone, and the caller discards the result
/// (ADR-006).
class SaveArchive
{
public:
  [[nodiscard]] static SaveArchive ForWriting();
  [[nodiscard]] static SaveArchive ForReading(std::vector<std::byte> _bytes);

  [[nodiscard]] bool IsReading() const noexcept
  {
    return m_reading;
  }
  [[nodiscard]] bool IsGood() const noexcept
  {
    return m_good;
  }

  /// Marks the archive as failed. A reader calls it when a value is out of its range.
  void Fail() noexcept
  {
    m_good = false;
  }

  template <std::integral T> void Value(T& _value);

  template <typename T>
    requires std::is_enum_v<T>
  void Value(T& _value);

  void Value(double& _value);
  void Value(std::string& _value);

  /// The number of items that follow. A reader fails when what is left of the archive cannot hold
  /// that many items of at least _minimumBytesEach, so a damaged count never becomes a huge
  /// allocation.
  void Count(std::uint64_t& _count, std::size_t _minimumBytesEach);

  /// A fixed value, such as a magic number: written as given, and a reader fails unless the same
  /// value is there.
  void Expect(std::uint32_t _value);

  /// True once a reader has consumed every byte.
  [[nodiscard]] bool AtEnd() const noexcept
  {
    return m_cursor == m_bytes.size();
  }

  [[nodiscard]] const std::vector<std::byte>& Bytes() const noexcept
  {
    return m_bytes;
  }

  /// FNV-1a over the bytes. Two archives of the same state written by the same build have the same
  /// hash; it identifies a state, and is not a defence against anyone.
  [[nodiscard]] std::uint64_t ContentHash() const noexcept;

  /// Writes the bytes to a temporary file beside _path and renames it over _path, so that a save
  /// interrupted half way leaves the previous one whole.
  [[nodiscard]] bool WriteToFile(const std::filesystem::path& _path) const;

  [[nodiscard]] static std::optional<SaveArchive> ReadFromFile(const std::filesystem::path& _path);

private:
  SaveArchive(bool _reading, std::vector<std::byte> _bytes) noexcept;

  void WriteLittleEndian(std::uint64_t _value, std::size_t _byteCount);
  [[nodiscard]] bool ReadLittleEndian(std::uint64_t& _value, std::size_t _byteCount) noexcept;

  std::vector<std::byte> m_bytes;
  std::size_t m_cursor = 0;
  bool m_reading = false;
  bool m_good = true;
};

template <std::integral T> void SaveArchive::Value(T& _value)
{
  if constexpr (std::same_as<T, bool>)
  {
    std::uint8_t raw = _value ? std::uint8_t{1} : std::uint8_t{0};
    Value(raw);
    if (m_reading && m_good)
    {
      if (raw > 1)
      {
        Fail();
        return;
      }
      _value = raw == 1;
    }
  }
  else
  {
    using Unsigned = std::make_unsigned_t<T>;
    if (m_reading)
    {
      std::uint64_t raw = 0;
      if (ReadLittleEndian(raw, sizeof(T)))
      {
        _value = static_cast<T>(static_cast<Unsigned>(raw));
      }
    }
    else
    {
      WriteLittleEndian(static_cast<std::uint64_t>(static_cast<Unsigned>(_value)), sizeof(T));
    }
  }
}

template <typename T>
  requires std::is_enum_v<T>
void SaveArchive::Value(T& _value)
{
  auto raw = static_cast<std::underlying_type_t<T>>(_value);
  Value(raw);
  if (m_reading && m_good)
  {
    _value = static_cast<T>(raw);
  }
}

} // namespace NeuronCore
