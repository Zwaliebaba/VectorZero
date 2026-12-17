#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace NeuronClient
{

// WAV files, read by our own code (R14, ADR-082): the game's sounds are RIFF WAVE files of uncompressed samples, which
// XAudio2 plays as they are. It has no Windows in it, so that the tests and the Linux preview read them alike.
//
//   Read     PCM of 8, 16, 24 or 32 bits and IEEE float of 32, from 1 to 8 channels at 1,000 to 200,000 samples a
//            second, XAudio2's range; WAVE_FORMAT_EXTENSIBLE whose sub-format is either. Chunks it does not know, such
//            as LIST, fact, cue and smpl, are skipped, and a chunk of odd length is followed by its pad byte.
//   Refused  a file that is not RIFF WAVE; a compressed format; no fmt or no data chunk; a block that is not the
//            channels' samples; data that is not whole blocks or holds none; a chunk that runs past the file; data of
//            more than the caller's bytes.

/// The WAVE_FORMAT tags the reader takes.
inline constexpr std::uint16_t WAV_FORMAT_PCM = 1;
inline constexpr std::uint16_t WAV_FORMAT_FLOAT = 3;

/// A sound, as its fmt chunk describes it and its data chunk holds it: frames of interleaved samples, little-endian.
struct WavSound
{
  std::uint16_t formatTag = WAV_FORMAT_PCM; // WAV_FORMAT_PCM or WAV_FORMAT_FLOAT, an extensible file's sub-format
  std::uint16_t channels = 0;
  std::uint32_t samplesPerSecond = 0;
  std::uint16_t bitsPerSample = 0;
  std::uint16_t blockBytes = 0; // one frame: every channel's sample
  std::vector<std::byte> samples;

  [[nodiscard]] std::size_t Frames() const noexcept
  {
    return blockBytes == 0 ? 0 : samples.size() / blockBytes;
  }
  [[nodiscard]] double Seconds() const noexcept
  {
    return samplesPerSecond == 0 ? 0.0 : static_cast<double>(Frames()) / static_cast<double>(samplesPerSecond);
  }
};

/// The WAV file _bytes, or why not. Data of more than _mostBytes is refused before it is copied.
[[nodiscard]] std::optional<std::string> DecodeWav(std::span<const std::byte> _bytes, std::size_t _mostBytes, WavSound& _outSound);

/// _sound as a WAV file of its format: the RIFF header, a plain fmt chunk and the data, for the tests and the tools.
[[nodiscard]] std::vector<std::byte> EncodeWav(const WavSound& _sound);

} // namespace NeuronClient
