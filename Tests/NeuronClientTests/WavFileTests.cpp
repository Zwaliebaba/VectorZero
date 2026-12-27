#include "pch.h"

#include "WavFile.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronClientTests
{

namespace
{

/// A sound of _frames frames, each sample's bytes counting up from 1, so that a byte out of place shows.
[[nodiscard]] NeuronClient::WavSound Sound(std::uint16_t _formatTag, std::uint16_t _channels, std::uint16_t _bits, std::uint32_t _rate,
                                           std::size_t _frames)
{
  NeuronClient::WavSound sound;
  sound.formatTag = _formatTag;
  sound.channels = _channels;
  sound.bitsPerSample = _bits;
  sound.samplesPerSecond = _rate;
  sound.blockBytes = static_cast<std::uint16_t>(_channels * (_bits / 8));
  for (std::size_t index = 0; index < _frames * sound.blockBytes; ++index)
  {
    sound.samples.push_back(static_cast<std::byte>((index + 1) & 0xFF));
  }
  return sound;
}

void Put16(std::vector<std::byte>& _bytes, std::size_t _at, std::uint16_t _value)
{
  _bytes[_at] = static_cast<std::byte>(_value & 0xFF);
  _bytes[_at + 1] = static_cast<std::byte>(_value >> 8);
}

void Put32(std::vector<std::byte>& _bytes, std::size_t _at, std::uint32_t _value)
{
  Put16(_bytes, _at, static_cast<std::uint16_t>(_value & 0xFFFF));
  Put16(_bytes, _at + 2, static_cast<std::uint16_t>(_value >> 16));
}

/// A chunk of _tag holding _body, with its pad byte when its length is odd.
[[nodiscard]] std::vector<std::byte> Chunk(std::string_view _tag, const std::vector<std::byte>& _body)
{
  std::vector<std::byte> bytes;
  for (const char letter : _tag)
  {
    bytes.push_back(static_cast<std::byte>(letter));
  }
  bytes.resize(8);
  Put32(bytes, 4, static_cast<std::uint32_t>(_body.size()));
  bytes.insert(bytes.end(), _body.begin(), _body.end());
  if ((_body.size() & 1) != 0)
  {
    bytes.push_back(std::byte{0});
  }
  return bytes;
}

/// RIFF WAVE around _chunks, in order.
[[nodiscard]] std::vector<std::byte> Riff(const std::vector<std::vector<std::byte>>& _chunks)
{
  std::vector<std::byte> bytes = {std::byte{'R'}, std::byte{'I'}, std::byte{'F'}, std::byte{'F'}, std::byte{0},   std::byte{0},
                                  std::byte{0},   std::byte{0},   std::byte{'W'}, std::byte{'A'}, std::byte{'V'}, std::byte{'E'}};
  for (const std::vector<std::byte>& chunk : _chunks)
  {
    bytes.insert(bytes.end(), chunk.begin(), chunk.end());
  }
  Put32(bytes, 4, static_cast<std::uint32_t>(bytes.size() - 8));
  return bytes;
}

/// A plain fmt chunk's body: tag, channels, rate, bytes a second, block and bits.
[[nodiscard]] std::vector<std::byte> Format(std::uint16_t _tag, std::uint16_t _channels, std::uint32_t _rate, std::uint16_t _block,
                                            std::uint16_t _bits)
{
  std::vector<std::byte> body(16);
  Put16(body, 0, _tag);
  Put16(body, 2, _channels);
  Put32(body, 4, _rate);
  Put32(body, 8, _rate * _block);
  Put16(body, 12, _block);
  Put16(body, 14, _bits);
  return body;
}

[[nodiscard]] std::wstring Wide(std::string_view _text)
{
  return {_text.begin(), _text.end()};
}

/// The reader's refusal of _bytes, which must have one, and must say _words.
void AssertRefused(const std::vector<std::byte>& _bytes, std::string_view _words, std::size_t _mostBytes = 1 << 20)
{
  NeuronClient::WavSound sound;
  const std::optional<std::string> fault = NeuronClient::DecodeWav(_bytes, _mostBytes, sound);
  Assert::IsTrue(fault.has_value(), (L"Refused: " + Wide(_words)).c_str());
  const std::string said = fault.value_or(std::string{});
  Assert::IsTrue(said.find(_words) != std::string::npos, Wide(said).c_str());
}

} // namespace

// ADR-082: our own WAV reader, held to files written by our own writer and to files built here byte by byte, good and bad
// on purpose.
TEST_CLASS(WavFileTests)
{
public:
  TEST_METHOD(EveryFormatTheGamePlaysReadsBackAsItWasWritten)
  {
    constexpr std::array<std::uint16_t, 4> BITS = {8, 16, 24, 32};
    constexpr std::array<std::uint16_t, 4> CHANNELS = {1, 2, 6, 8};
    for (const std::uint16_t bits : BITS)
    {
      for (const std::uint16_t channels : CHANNELS)
      {
        const NeuronClient::WavSound written = Sound(NeuronClient::WAV_FORMAT_PCM, channels, bits, 44'100, 37);
        NeuronClient::WavSound read;
        const std::optional<std::string> fault = NeuronClient::DecodeWav(NeuronClient::EncodeWav(written), 1 << 20, read);
        Assert::IsFalse(fault.has_value(), Wide(fault.value_or(std::string{})).c_str());
        Assert::AreEqual(written.formatTag, read.formatTag);
        Assert::AreEqual(written.channels, read.channels);
        Assert::AreEqual(written.samplesPerSecond, read.samplesPerSecond);
        Assert::AreEqual(written.bitsPerSample, read.bitsPerSample);
        Assert::AreEqual(written.blockBytes, read.blockBytes);
        Assert::IsTrue(written.samples == read.samples);
        Assert::AreEqual<std::size_t>(37, read.Frames());
      }
    }
    const NeuronClient::WavSound written = Sound(NeuronClient::WAV_FORMAT_FLOAT, 2, 32, 48'000, 48'000);
    NeuronClient::WavSound read;
    Assert::IsFalse(NeuronClient::DecodeWav(NeuronClient::EncodeWav(written), 1 << 20, read).has_value());
    Assert::AreEqual(NeuronClient::WAV_FORMAT_FLOAT, read.formatTag);
    Assert::AreEqual(1.0, read.Seconds(), 1e-12);
  }

  TEST_METHOD(AnExtensibleFileIsReadAsItsSubFormat)
  {
    // WAVEFORMATEXTENSIBLE, as many editors write anything past 16 bits or two channels: its sub-format's GUID begins
    // with the format it stands for.
    std::vector<std::byte> format = Format(0xFFFE, 2, 48'000, 6, 24);
    format.resize(40);
    Put16(format, 16, 22);  // cbSize
    Put16(format, 18, 24);  // valid bits
    Put32(format, 20, 0x3); // front left and right
    Put16(format, 24, 1);   // KSDATAFORMAT_SUBTYPE_PCM's first two bytes
    const std::vector<std::byte> data(60, std::byte{7});
    NeuronClient::WavSound read;
    const std::optional<std::string> fault = NeuronClient::DecodeWav(Riff({Chunk("fmt ", format), Chunk("data", data)}), 1 << 20, read);
    Assert::IsFalse(fault.has_value(), Wide(fault.value_or(std::string{})).c_str());
    Assert::AreEqual(NeuronClient::WAV_FORMAT_PCM, read.formatTag);
    Assert::AreEqual<std::uint16_t>(24, read.bitsPerSample);
    Assert::AreEqual<std::size_t>(10, read.Frames());
  }

  TEST_METHOD(ChunksItDoesNotKnowAreSkippedWithTheirPadBytes)
  {
    // A LIST of odd length before fmt, its pad byte after it, and a cue chunk between fmt and data.
    const std::vector<std::byte> list(5, std::byte{'x'});
    const std::vector<std::byte> cue(4, std::byte{0});
    const std::vector<std::byte> data = {std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}};
    NeuronClient::WavSound read;
    const std::optional<std::string> fault = NeuronClient::DecodeWav(
      Riff({Chunk("LIST", list), Chunk("fmt ", Format(1, 1, 22'050, 2, 16)), Chunk("cue ", cue), Chunk("data", data)}), 1 << 20, read);
    Assert::IsFalse(fault.has_value(), Wide(fault.value_or(std::string{})).c_str());
    Assert::IsTrue(read.samples == data);
  }

  TEST_METHOD(AFileItCannotPlayIsRefusedWithItsReason)
  {
    const std::vector<std::byte> data(8, std::byte{0});
    AssertRefused({std::byte{'R'}, std::byte{'I'}, std::byte{'F'}}, "not a RIFF WAVE");
    std::vector<std::byte> riff = Riff({Chunk("fmt ", Format(1, 2, 44'100, 4, 16)), Chunk("data", data)});
    riff[8] = std::byte{'A'};
    AssertRefused(riff, "not a RIFF WAVE");
    AssertRefused(Riff({Chunk("fmt ", Format(2, 2, 44'100, 4, 4)), Chunk("data", data)}), "compressed");
    AssertRefused(Riff({Chunk("fmt ", Format(1, 2, 44'100, 4, 12)), Chunk("data", data)}), "12 bits");
    AssertRefused(Riff({Chunk("fmt ", Format(3, 2, 44'100, 16, 64)), Chunk("data", data)}), "float of 64 bits");
    AssertRefused(Riff({Chunk("fmt ", Format(1, 0, 44'100, 0, 16)), Chunk("data", data)}), "0 channels");
    AssertRefused(Riff({Chunk("fmt ", Format(1, 9, 44'100, 18, 16)), Chunk("data", data)}), "9 channels");
    AssertRefused(Riff({Chunk("fmt ", Format(1, 1, 500, 2, 16)), Chunk("data", data)}), "500 samples a second");
    AssertRefused(Riff({Chunk("fmt ", Format(1, 2, 44'100, 2, 16)), Chunk("data", data)}), "block is 2 bytes");
    AssertRefused(Riff({Chunk("data", data)}), "no fmt chunk");
    AssertRefused(Riff({Chunk("fmt ", Format(1, 2, 44'100, 4, 16))}), "no data chunk");
    AssertRefused(Riff({Chunk("fmt ", Format(1, 2, 44'100, 4, 16)), Chunk("data", std::vector<std::byte>(6))}), "whole number");
    AssertRefused(Riff({Chunk("fmt ", Format(1, 2, 44'100, 4, 16)), Chunk("data", {})}), "whole number");
    AssertRefused(Riff({Chunk("fmt ", Format(1, 2, 44'100, 4, 16)), Chunk("data", data)}), "over the 4 a sound may hold", 4);
    std::vector<std::byte> past = Riff({Chunk("fmt ", Format(1, 2, 44'100, 4, 16)), Chunk("data", data)});
    Put32(past, past.size() - data.size() - 4, 9'999);
    AssertRefused(past, "runs past the file");
    std::vector<std::byte> shortRiff = Riff({Chunk("fmt ", Format(1, 2, 44'100, 4, 16)), Chunk("data", data)});
    Put32(shortRiff, 4, 9'999);
    AssertRefused(shortRiff, "RIFF chunk says");
  }
};

// ADR-082: the sounds the game ships are read by the game's reader, from beside this DLL, where the build copies them as
// it does beside the executable.
TEST_CLASS(GameSoundTests)
{
public:
  TEST_METHOD(EverySoundInGameDataIsRead)
  {
    HMODULE module = nullptr;
    const BOOL found = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                          reinterpret_cast<LPCWSTR>(&NeuronClient::DecodeWav), &module);
    Assert::IsTrue(found != FALSE);
    std::wstring path(MAX_PATH, L'\0');
    const DWORD length = GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
    Assert::IsTrue(length > 0 && length < path.size());
    path.resize(length);
    const std::filesystem::path folder = std::filesystem::path(path).parent_path() / L"GameData" / L"Audio";
    std::size_t read = 0;
    for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(folder))
    {
      if (entry.path().extension() != L".wav")
      {
        continue;
      }
      std::ifstream file(entry.path(), std::ios::binary);
      const std::vector<char> chars((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
      const std::vector<std::byte> bytes(reinterpret_cast<const std::byte*>(chars.data()),
                                         reinterpret_cast<const std::byte*>(chars.data()) + chars.size());
      NeuronClient::WavSound sound;
      const std::optional<std::string> fault = NeuronClient::DecodeWav(bytes, std::size_t{512} << 20, sound);
      Assert::IsFalse(fault.has_value(), (entry.path().filename().wstring() + L": " + Wide(fault.value_or(std::string{}))).c_str());
      // The two loops run for seconds; a cue of the interface may be a tick of some milliseconds (D329).
      const bool loop = entry.path().filename() == L"Background.wav" || entry.path().filename() == L"ShipEngine.wav";
      Assert::IsTrue(sound.Seconds() > (loop ? 0.5 : 0.02), entry.path().filename().c_str());
      ++read;
    }
    Assert::IsTrue(
      read >= 19,
      L"The background, the film's score, the ship's engine and its core's flow, the four cues, the arrival's three, the world's "
      L"four, the premise's three lines and the charter at least");
  }
};

} // namespace NeuronClientTests
