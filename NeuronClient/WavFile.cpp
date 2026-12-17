#include "pch.h"

#include "WavFile.h"

#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace NeuronClient
{

namespace
{

constexpr std::uint16_t WAV_FORMAT_EXTENSIBLE = 0xFFFE;
constexpr std::uint16_t MOST_CHANNELS = 8;
constexpr std::uint32_t FEWEST_SAMPLES_PER_SECOND = 1'000; // XAUDIO2_MIN_SAMPLE_RATE
constexpr std::uint32_t MOST_SAMPLES_PER_SECOND = 200'000; // XAUDIO2_MAX_SAMPLE_RATE
constexpr std::size_t PLAIN_FORMAT_BYTES = 16;             // WAVEFORMAT and its bits per sample
constexpr std::size_t EXTENSIBLE_FORMAT_BYTES = 40;        // WAVEFORMATEXTENSIBLE
constexpr std::size_t SUB_FORMAT_OFFSET = 24;              // where its sub-format's GUID begins
constexpr std::size_t CHUNK_HEADER_BYTES = 8;

[[nodiscard]] std::uint16_t Read16(std::span<const std::byte> _bytes, std::size_t _at) noexcept
{
  return static_cast<std::uint16_t>(std::to_integer<std::uint16_t>(_bytes[_at]) | (std::to_integer<std::uint16_t>(_bytes[_at + 1]) << 8));
}

[[nodiscard]] std::uint32_t Read32(std::span<const std::byte> _bytes, std::size_t _at) noexcept
{
  return static_cast<std::uint32_t>(Read16(_bytes, _at)) | (static_cast<std::uint32_t>(Read16(_bytes, _at + 2)) << 16);
}

[[nodiscard]] bool IsTag(std::span<const std::byte> _bytes, std::size_t _at, std::string_view _tag) noexcept
{
  for (std::size_t index = 0; index < _tag.size(); ++index)
  {
    if (std::to_integer<char>(_bytes[_at + index]) != _tag[index])
    {
      return false;
    }
  }
  return true;
}

void Put16(std::vector<std::byte>& _bytes, std::uint16_t _value)
{
  _bytes.push_back(static_cast<std::byte>(_value & 0xFF));
  _bytes.push_back(static_cast<std::byte>(_value >> 8));
}

void Put32(std::vector<std::byte>& _bytes, std::uint32_t _value)
{
  Put16(_bytes, static_cast<std::uint16_t>(_value & 0xFFFF));
  Put16(_bytes, static_cast<std::uint16_t>(_value >> 16));
}

void PutTag(std::vector<std::byte>& _bytes, std::string_view _tag)
{
  for (const char letter : _tag)
  {
    _bytes.push_back(static_cast<std::byte>(letter));
  }
}

/// Reads the fmt chunk's _body into _outSound, or says why not.
[[nodiscard]] std::optional<std::string> ReadFormat(std::span<const std::byte> _body, WavSound& _outSound)
{
  if (_body.size() < PLAIN_FORMAT_BYTES)
  {
    return std::format("its fmt chunk is {} bytes, under the {} of a plain format", _body.size(), PLAIN_FORMAT_BYTES);
  }
  std::uint16_t tag = Read16(_body, 0);
  if (tag == WAV_FORMAT_EXTENSIBLE)
  {
    if (_body.size() < EXTENSIBLE_FORMAT_BYTES)
    {
      return std::format("its extensible fmt chunk is {} bytes, under {}", _body.size(), EXTENSIBLE_FORMAT_BYTES);
    }
    // The sub-format's GUID begins with the format tag it stands for; the rest of it is KSDATAFORMAT's.
    tag = Read16(_body, SUB_FORMAT_OFFSET);
  }
  _outSound.formatTag = tag;
  _outSound.channels = Read16(_body, 2);
  _outSound.samplesPerSecond = Read32(_body, 4);
  _outSound.blockBytes = Read16(_body, 12);
  _outSound.bitsPerSample = Read16(_body, 14);
  const std::uint16_t bits = _outSound.bitsPerSample;
  if (tag == WAV_FORMAT_PCM)
  {
    if (bits != 8 && bits != 16 && bits != 24 && bits != 32)
    {
      return std::format("it is PCM of {} bits a sample; 8, 16, 24 and 32 are read", bits);
    }
  }
  else if (tag == WAV_FORMAT_FLOAT)
  {
    if (bits != 32)
    {
      return std::format("it is float of {} bits a sample; 32 is read", bits);
    }
  }
  else
  {
    return std::format("its format is 0x{:04X}, not PCM or float: a compressed WAV is not read", tag);
  }
  if (_outSound.channels == 0 || _outSound.channels > MOST_CHANNELS)
  {
    return std::format("it has {} channels; 1 to {} are read", _outSound.channels, MOST_CHANNELS);
  }
  if (_outSound.samplesPerSecond < FEWEST_SAMPLES_PER_SECOND || _outSound.samplesPerSecond > MOST_SAMPLES_PER_SECOND)
  {
    return std::format("it has {} samples a second; {} to {} are played", _outSound.samplesPerSecond, FEWEST_SAMPLES_PER_SECOND,
                       MOST_SAMPLES_PER_SECOND);
  }
  if (_outSound.blockBytes != _outSound.channels * (bits / 8))
  {
    return std::format("its block is {} bytes, not {} channels of {} bits", _outSound.blockBytes, _outSound.channels, bits);
  }
  return std::nullopt;
}

} // namespace

std::optional<std::string> DecodeWav(std::span<const std::byte> _bytes, std::size_t _mostBytes, WavSound& _outSound)
{
  _outSound = {};
  if (_bytes.size() < 12 || !IsTag(_bytes, 0, "RIFF") || !IsTag(_bytes, 8, "WAVE"))
  {
    return std::string("it is not a RIFF WAVE file");
  }
  const std::size_t riffEnd = static_cast<std::size_t>(Read32(_bytes, 4)) + CHUNK_HEADER_BYTES;
  if (riffEnd > _bytes.size())
  {
    return std::format("its RIFF chunk says {} bytes and the file has {}", riffEnd, _bytes.size());
  }
  bool haveFormat = false;
  std::optional<std::span<const std::byte>> data;
  std::size_t at = 12;
  while (at + CHUNK_HEADER_BYTES <= riffEnd)
  {
    const std::size_t length = Read32(_bytes, at + 4);
    const std::size_t body = at + CHUNK_HEADER_BYTES;
    if (length > riffEnd - body)
    {
      return std::format("a chunk at byte {} runs past the file", at);
    }
    if (IsTag(_bytes, at, "fmt "))
    {
      if (const std::optional<std::string> fault = ReadFormat(_bytes.subspan(body, length), _outSound); fault.has_value())
      {
        return fault;
      }
      haveFormat = true;
    }
    else if (IsTag(_bytes, at, "data"))
    {
      data = _bytes.subspan(body, length);
    }
    // A chunk of odd length is followed by a pad byte, which the length does not count.
    at = body + length + (length & 1);
  }
  if (!haveFormat)
  {
    return std::string("it has no fmt chunk");
  }
  if (!data.has_value())
  {
    return std::string("it has no data chunk");
  }
  if (data->empty() || data->size() % _outSound.blockBytes != 0)
  {
    return std::format("its data is {} bytes, not a whole number of {}-byte blocks", data->size(), _outSound.blockBytes);
  }
  if (data->size() > _mostBytes)
  {
    return std::format("its data is {} bytes, over the {} a sound may hold", data->size(), _mostBytes);
  }
  _outSound.samples.assign(data->begin(), data->end());
  return std::nullopt;
}

std::vector<std::byte> EncodeWav(const WavSound& _sound)
{
  const std::size_t pad = _sound.samples.size() & 1;
  std::vector<std::byte> bytes;
  bytes.reserve(44 + _sound.samples.size() + pad);
  PutTag(bytes, "RIFF");
  Put32(bytes, static_cast<std::uint32_t>(4 + CHUNK_HEADER_BYTES + PLAIN_FORMAT_BYTES + CHUNK_HEADER_BYTES + _sound.samples.size() + pad));
  PutTag(bytes, "WAVE");
  PutTag(bytes, "fmt ");
  Put32(bytes, static_cast<std::uint32_t>(PLAIN_FORMAT_BYTES));
  Put16(bytes, _sound.formatTag);
  Put16(bytes, _sound.channels);
  Put32(bytes, _sound.samplesPerSecond);
  Put32(bytes, _sound.samplesPerSecond * _sound.blockBytes);
  Put16(bytes, _sound.blockBytes);
  Put16(bytes, _sound.bitsPerSample);
  PutTag(bytes, "data");
  Put32(bytes, static_cast<std::uint32_t>(_sound.samples.size()));
  bytes.insert(bytes.end(), _sound.samples.begin(), _sound.samples.end());
  if (pad != 0)
  {
    bytes.push_back(std::byte{0});
  }
  return bytes;
}

} // namespace NeuronClient
