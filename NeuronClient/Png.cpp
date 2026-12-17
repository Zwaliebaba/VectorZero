#include "pch.h"

#include "Png.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <string_view>
#include <utility>

namespace NeuronClient
{

namespace
{

// ── Inflate (RFC 1950, 1951) ─────────────────────────────────────────────────────────────────────────────────────────

constexpr int MAX_CODE_BITS = 15;
constexpr int FAST_BITS = 10; // a code this long or shorter is found by one look in a table
constexpr int LITERAL_CODES = 288;
constexpr int DISTANCE_CODES = 30;
constexpr int END_OF_BLOCK = 256;
constexpr std::uint32_t ADLER_MOD = 65'521;

constexpr std::array<std::uint16_t, 29> LENGTH_BASE = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                                       31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr std::array<std::uint8_t, 29> LENGTH_EXTRA = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                                       2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
constexpr std::array<std::uint16_t, 30> DISTANCE_BASE = {1,    2,    3,    4,    5,    7,    9,    13,    17,    25,
                                                         33,   49,   65,   97,   129,  193,  257,  385,   513,   769,
                                                         1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
constexpr std::array<std::uint8_t, 30> DISTANCE_EXTRA = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                                         6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
// The order the code lengths' code lengths come in.
constexpr std::array<std::uint8_t, 19> LENGTH_ORDER = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

/// The stream's bits, the first in each byte's lowest bit.
class BitReader
{
public:
  explicit BitReader(std::span<const std::byte> _bytes) noexcept
    : m_bytes(_bytes)
  {
  }

  /// _count bits, 0 to 24, or nothing past the end.
  [[nodiscard]] bool Take(int _count, std::uint32_t& _outValue) noexcept
  {
    if (!Have(_count))
    {
      return false;
    }
    _outValue = static_cast<std::uint32_t>(m_buffer & ((1ull << _count) - 1));
    m_buffer >>= _count;
    m_held -= _count;
    return true;
  }

  /// The next _count bits without taking them, as many as there are, 0 past the end.
  [[nodiscard]] std::uint32_t Peek(int _count) noexcept
  {
    static_cast<void>(Have(_count));
    return static_cast<std::uint32_t>(m_buffer & ((1ull << _count) - 1));
  }

  /// Drops _count bits Peek showed; false when there were not that many.
  [[nodiscard]] bool Drop(int _count) noexcept
  {
    if (m_held < _count)
    {
      return false;
    }
    m_buffer >>= _count;
    m_held -= _count;
    return true;
  }

  /// To the next whole byte, as a stored block starts.
  void ToByte() noexcept
  {
    const int extra = m_held % 8;
    m_buffer >>= extra;
    m_held -= extra;
  }

  /// _count whole bytes, after ToByte, written at _out + _written, which has room for them; or nothing past the end.
  [[nodiscard]] bool Bytes(std::size_t _count, std::uint8_t* _out, std::size_t& _written) noexcept
  {
    while (_count > 0 && m_held >= 8)
    {
      _out[_written++] = static_cast<std::uint8_t>(m_buffer & 0xFFu);
      m_buffer >>= 8;
      m_held -= 8;
      --_count;
    }
    if (_count > m_bytes.size() - m_at)
    {
      return false;
    }
    if (_count > 0)
    {
      std::memcpy(_out + _written, m_bytes.data() + m_at, _count);
    }
    _written += _count;
    m_at += _count;
    return true;
  }

  /// Where the stream is, in whole bytes, the bits held given back.
  [[nodiscard]] std::size_t ByteAt() const noexcept
  {
    return m_at - static_cast<std::size_t>(m_held / 8);
  }

private:
  [[nodiscard]] bool Have(int _count) noexcept
  {
    while (m_held < _count && m_at < m_bytes.size())
    {
      m_buffer |= static_cast<std::uint64_t>(std::to_integer<std::uint8_t>(m_bytes[m_at])) << m_held;
      ++m_at;
      m_held += 8;
    }
    return m_held >= _count;
  }

  std::span<const std::byte> m_bytes;
  std::size_t m_at = 0;
  std::uint64_t m_buffer = 0;
  int m_held = 0;
};

/// A canonical Huffman code: a table for the short codes, and the counts and symbols for the long ones.
struct Huffman
{
  std::array<std::uint16_t, MAX_CODE_BITS + 1> counts = {};
  std::vector<std::uint16_t> symbols;                   // by code, shortest first
  std::array<std::uint16_t, 1u << FAST_BITS> fast = {}; // symbol << 4 | length; 0 where no short code ends
};

/// Builds _outCode from _lengths. False for a code that is over-subscribed, or incomplete when more than one symbol has a
/// code (RFC 1951 allows an incomplete code only of one, for the distances).
[[nodiscard]] bool Build(std::span<const std::uint8_t> _lengths, Huffman& _outCode)
{
  _outCode = Huffman{};
  for (const std::uint8_t length : _lengths)
  {
    ++_outCode.counts[length];
  }
  const int used = static_cast<int>(_lengths.size()) - _outCode.counts[0];
  int left = 1;
  for (int length = 1; length <= MAX_CODE_BITS; ++length)
  {
    left <<= 1;
    left -= _outCode.counts[static_cast<std::size_t>(length)];
    if (left < 0)
    {
      return false;
    }
  }
  if (left > 0 && used > 1)
  {
    return false;
  }
  std::array<std::uint16_t, MAX_CODE_BITS + 2> offsets = {};
  for (int length = 1; length <= MAX_CODE_BITS; ++length)
  {
    offsets[static_cast<std::size_t>(length) + 1] =
      static_cast<std::uint16_t>(offsets[static_cast<std::size_t>(length)] + _outCode.counts[static_cast<std::size_t>(length)]);
  }
  _outCode.symbols.assign(static_cast<std::size_t>(used), 0);
  std::array<std::uint16_t, MAX_CODE_BITS + 2> next = offsets;
  for (std::size_t symbol = 0; symbol < _lengths.size(); ++symbol)
  {
    if (_lengths[symbol] != 0)
    {
      _outCode.symbols[next[_lengths[symbol]]++] = static_cast<std::uint16_t>(symbol);
    }
  }
  // The table: each short code, its bits reversed as the stream sends them, at every entry that begins with it.
  std::uint32_t code = 0;
  std::size_t index = 0;
  for (int length = 1; length <= MAX_CODE_BITS; ++length)
  {
    for (std::uint16_t count = 0; count < _outCode.counts[static_cast<std::size_t>(length)]; ++count, ++code, ++index)
    {
      if (length > FAST_BITS)
      {
        continue;
      }
      std::uint32_t reversed = 0;
      for (int bit = 0; bit < length; ++bit)
      {
        reversed |= ((code >> bit) & 1u) << (length - 1 - bit);
      }
      const auto entry = static_cast<std::uint16_t>((_outCode.symbols[index] << 4) | static_cast<std::uint16_t>(length));
      for (std::uint32_t fill = reversed; fill < (1u << FAST_BITS); fill += 1u << length)
      {
        _outCode.fast[fill] = entry;
      }
    }
    code <<= 1;
  }
  return true;
}

/// The next symbol of _code, or nothing for a code the stream does not hold.
[[nodiscard]] bool Decode(BitReader& _reader, const Huffman& _code, int& _outSymbol) noexcept
{
  const std::uint32_t peeked = _reader.Peek(FAST_BITS);
  const std::uint16_t entry = _code.fast[peeked];
  if (entry != 0)
  {
    _outSymbol = entry >> 4;
    return _reader.Drop(entry & 0xF);
  }
  // A long code, a bit at a time (puff's walk of the counts).
  int code = 0;
  int first = 0;
  int index = 0;
  for (int length = 1; length <= MAX_CODE_BITS; ++length)
  {
    std::uint32_t bit = 0;
    if (!_reader.Take(1, bit))
    {
      return false;
    }
    code |= static_cast<int>(bit);
    const int count = _code.counts[static_cast<std::size_t>(length)];
    if (code - count < first)
    {
      const std::size_t at = static_cast<std::size_t>(index) + static_cast<std::size_t>(code - first);
      if (at >= _code.symbols.size())
      {
        return false;
      }
      _outSymbol = _code.symbols[at];
      return true;
    }
    index += count;
    first += count;
    first <<= 1;
    code <<= 1;
  }
  return false;
}

/// A block's codes inflated into _out, which holds _limit bytes, _written of them so far, and _written moved past them at
/// the block's end. The bytes are written through a pointer, every bound checked first: an indexed vector's own checks, a
/// byte at a time, were most of a Debug load (ADR-081). The count is a local, which a byte written cannot alias.
[[nodiscard]] std::optional<std::string> Codes(BitReader& _reader, std::uint8_t* _out, std::size_t& _written, std::size_t _limit,
                                               const Huffman& _literals, const Huffman& _distances)
{
  std::size_t written = _written;
  for (;;)
  {
    int symbol = 0;
    if (!Decode(_reader, _literals, symbol))
    {
      return std::string("the deflate stream holds a code it does not define, or ends");
    }
    if (symbol < END_OF_BLOCK)
    {
      if (written >= _limit)
      {
        return std::string("the deflate stream holds more than the image");
      }
      _out[written++] = static_cast<std::uint8_t>(symbol);
      continue;
    }
    if (symbol == END_OF_BLOCK)
    {
      _written = written;
      return std::nullopt;
    }
    const std::size_t lengthAt = static_cast<std::size_t>(symbol - END_OF_BLOCK - 1);
    if (lengthAt >= LENGTH_BASE.size())
    {
      return std::string("a length code past the last");
    }
    std::uint32_t extra = 0;
    if (!_reader.Take(LENGTH_EXTRA[lengthAt], extra))
    {
      return std::string("the deflate stream ends in a length");
    }
    const std::size_t length = LENGTH_BASE[lengthAt] + extra;
    int distanceSymbol = 0;
    if (!Decode(_reader, _distances, distanceSymbol) || distanceSymbol >= DISTANCE_CODES)
    {
      return std::string("a distance code the stream does not define");
    }
    const auto distanceAt = static_cast<std::size_t>(distanceSymbol);
    if (!_reader.Take(DISTANCE_EXTRA[distanceAt], extra))
    {
      return std::string("the deflate stream ends in a distance");
    }
    const std::size_t distance = DISTANCE_BASE[distanceAt] + extra;
    if (distance > written)
    {
      return std::string("a distance back past the start of the output");
    }
    if (length > _limit - written)
    {
      return std::string("the deflate stream holds more than the image");
    }
    // A byte at a time, as a match may overlap what it writes.
    const std::uint8_t* from = _out + (written - distance);
    std::uint8_t* to = _out + written;
    for (std::size_t at = 0; at < length; ++at)
    {
      to[at] = from[at];
    }
    written += length;
  }
}

[[nodiscard]] Huffman FixedLiterals()
{
  std::array<std::uint8_t, LITERAL_CODES> lengths = {};
  std::fill(lengths.begin(), lengths.begin() + 144, std::uint8_t{8});
  std::fill(lengths.begin() + 144, lengths.begin() + 256, std::uint8_t{9});
  std::fill(lengths.begin() + 256, lengths.begin() + 280, std::uint8_t{7});
  std::fill(lengths.begin() + 280, lengths.end(), std::uint8_t{8});
  Huffman code;
  static_cast<void>(Build(lengths, code));
  return code;
}

[[nodiscard]] Huffman FixedDistances()
{
  // 32 codes of 5 bits, a whole code; 30 and 31 never come, and Codes refuses them.
  std::array<std::uint8_t, DISTANCE_CODES + 2> lengths = {};
  lengths.fill(5);
  Huffman code;
  static_cast<void>(Build(lengths, code));
  return code;
}

[[nodiscard]] std::optional<std::string> Dynamic(BitReader& _reader, Huffman& _outLiterals, Huffman& _outDistances)
{
  std::uint32_t literalCount = 0;
  std::uint32_t distanceCount = 0;
  std::uint32_t lengthCount = 0;
  if (!_reader.Take(5, literalCount) || !_reader.Take(5, distanceCount) || !_reader.Take(4, lengthCount))
  {
    return std::string("the deflate stream ends in a block's header");
  }
  literalCount += 257;
  distanceCount += 1;
  lengthCount += 4;
  if (literalCount > 286 || distanceCount > 30)
  {
    return std::string("a block with more codes than deflate has");
  }
  std::array<std::uint8_t, 19> lengthLengths = {};
  for (std::uint32_t at = 0; at < lengthCount; ++at)
  {
    std::uint32_t length = 0;
    if (!_reader.Take(3, length))
    {
      return std::string("the deflate stream ends in a block's header");
    }
    lengthLengths[LENGTH_ORDER[at]] = static_cast<std::uint8_t>(length);
  }
  Huffman lengthCode;
  if (!Build(lengthLengths, lengthCode))
  {
    return std::string("a block's code of code lengths is not a code");
  }
  std::array<std::uint8_t, 316> lengths = {};
  std::uint32_t at = 0;
  while (at < literalCount + distanceCount)
  {
    int symbol = 0;
    if (!Decode(_reader, lengthCode, symbol))
    {
      return std::string("a block's code lengths hold a code they do not define");
    }
    if (symbol < 16)
    {
      lengths[at++] = static_cast<std::uint8_t>(symbol);
      continue;
    }
    std::uint8_t repeated = 0;
    std::uint32_t times = 0;
    std::uint32_t extra = 0;
    if (symbol == 16)
    {
      if (at == 0)
      {
        return std::string("a block repeats a code length before the first");
      }
      repeated = lengths[at - 1];
      if (!_reader.Take(2, extra))
      {
        return std::string("the deflate stream ends in a block's header");
      }
      times = 3 + extra;
    }
    else if (symbol == 17)
    {
      if (!_reader.Take(3, extra))
      {
        return std::string("the deflate stream ends in a block's header");
      }
      times = 3 + extra;
    }
    else
    {
      if (!_reader.Take(7, extra))
      {
        return std::string("the deflate stream ends in a block's header");
      }
      times = 11 + extra;
    }
    if (at + times > literalCount + distanceCount)
    {
      return std::string("a block's code lengths run past their count");
    }
    for (std::uint32_t time = 0; time < times; ++time)
    {
      lengths[at++] = repeated;
    }
  }
  if (lengths[END_OF_BLOCK] == 0)
  {
    return std::string("a block with no code for its end");
  }
  if (!Build(std::span(lengths).first(literalCount), _outLiterals) ||
      !Build(std::span(lengths).subspan(literalCount, distanceCount), _outDistances))
  {
    return std::string("a block's literal or distance code is not a code");
  }
  return std::nullopt;
}

[[nodiscard]] std::uint32_t Adler32(std::span<const std::uint8_t> _bytes) noexcept
{
  // The sums are taken modulo only every ADLER_RUN bytes, the most that cannot overflow 32 bits, as zlib does.
  constexpr std::size_t ADLER_RUN = 5'552;
  std::uint32_t low = 1;
  std::uint32_t high = 0;
  const std::uint8_t* const bytes = _bytes.data();
  for (std::size_t first = 0; first < _bytes.size(); first += ADLER_RUN)
  {
    const std::size_t end = std::min(_bytes.size(), first + ADLER_RUN);
    for (std::size_t at = first; at < end; ++at)
    {
      low += bytes[at];
      high += low;
    }
    low %= ADLER_MOD;
    high %= ADLER_MOD;
  }
  return (high << 16) | low;
}

// ── PNG ──────────────────────────────────────────────────────────────────────────────────────────────────────────────

constexpr std::array<std::uint8_t, 8> SIGNATURE = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
constexpr std::uint32_t CHUNK_LIMIT = 0x7FFF'FFFFu;
constexpr std::uint8_t GRAY = 0;
constexpr std::uint8_t RGB = 2;
constexpr std::uint8_t PALETTE = 3;
constexpr std::uint8_t GRAY_ALPHA = 4;
constexpr std::uint8_t RGBA = 6;

[[nodiscard]] std::array<std::uint32_t, 256> CrcTable() noexcept
{
  std::array<std::uint32_t, 256> table = {};
  for (std::uint32_t at = 0; at < table.size(); ++at)
  {
    std::uint32_t value = at;
    for (int bit = 0; bit < 8; ++bit)
    {
      value = (value & 1u) != 0 ? 0xEDB8'8320u ^ (value >> 1) : value >> 1;
    }
    table[at] = value;
  }
  return table;
}

[[nodiscard]] std::uint32_t Crc32(std::span<const std::byte> _bytes) noexcept
{
  static const std::array<std::uint32_t, 256> TABLE = CrcTable();
  std::uint32_t crc = 0xFFFF'FFFFu;
  for (const std::byte byte : _bytes)
  {
    crc = TABLE[(crc ^ std::to_integer<std::uint32_t>(byte)) & 0xFFu] ^ (crc >> 8);
  }
  return crc ^ 0xFFFF'FFFFu;
}

[[nodiscard]] std::uint32_t BigEndian(std::span<const std::byte> _bytes, std::size_t _at) noexcept
{
  return (std::to_integer<std::uint32_t>(_bytes[_at]) << 24) | (std::to_integer<std::uint32_t>(_bytes[_at + 1]) << 16) |
         (std::to_integer<std::uint32_t>(_bytes[_at + 2]) << 8) | std::to_integer<std::uint32_t>(_bytes[_at + 3]);
}

[[nodiscard]] std::uint8_t Paeth(int _left, int _up, int _upLeft) noexcept
{
  const int estimate = _left + _up - _upLeft;
  const int toLeft = std::abs(estimate - _left);
  const int toUp = std::abs(estimate - _up);
  const int toUpLeft = std::abs(estimate - _upLeft);
  if (toLeft <= toUp && toLeft <= toUpLeft)
  {
    return static_cast<std::uint8_t>(_left);
  }
  return static_cast<std::uint8_t>(toUp <= toUpLeft ? _up : _upLeft);
}

/// The image's header, read from IHDR.
struct Header
{
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::uint8_t depth = 0;
  std::uint8_t color = 0;
  std::size_t channels = 0;
};

[[nodiscard]] std::optional<std::string> ReadHeader(std::span<const std::byte> _data, std::uint32_t _mostPixels, Header& _out)
{
  if (_data.size() != 13)
  {
    return std::string("IHDR is not 13 bytes");
  }
  _out.width = BigEndian(_data, 0);
  _out.height = BigEndian(_data, 4);
  _out.depth = std::to_integer<std::uint8_t>(_data[8]);
  _out.color = std::to_integer<std::uint8_t>(_data[9]);
  if (_out.width == 0 || _out.height == 0)
  {
    return std::string("an image of no pixels");
  }
  if (_out.width > _mostPixels || _out.height > _mostPixels)
  {
    return std::format("{} x {} pixels, over the {} a side an image may be", _out.width, _out.height, _mostPixels);
  }
  if (std::to_integer<int>(_data[10]) != 0 || std::to_integer<int>(_data[11]) != 0)
  {
    return std::string("a compression or filter method PNG does not define");
  }
  if (std::to_integer<int>(_data[12]) != 0)
  {
    return std::string("an interlaced image: export it without interlacing");
  }
  switch (_out.color)
  {
  case GRAY:
    _out.channels = 1;
    break;
  case RGB:
    _out.channels = 3;
    break;
  case PALETTE:
    _out.channels = 1;
    break;
  case GRAY_ALPHA:
    _out.channels = 2;
    break;
  case RGBA:
    _out.channels = 4;
    break;
  default:
    return std::format("colour type {}, which PNG does not define", _out.color);
  }
  const bool paletteDepth = _out.depth == 1 || _out.depth == 2 || _out.depth == 4 || _out.depth == 8;
  if (_out.color == PALETTE ? !paletteDepth : _out.depth != 8 && _out.depth != 16)
  {
    return std::format("{} bits of colour type {}: the game reads 8 or 16 bits, or a palette of 1 to 8", _out.depth, _out.color);
  }
  return std::nullopt;
}

} // namespace

std::optional<std::string> InflateZlib(std::span<const std::byte> _stream, std::size_t _expectedBytes, std::vector<std::uint8_t>& _outBytes)
{
  _outBytes.clear();
  if (_stream.size() < 6)
  {
    return std::string("a zlib stream shorter than its header and check");
  }
  const std::uint32_t method = std::to_integer<std::uint32_t>(_stream[0]);
  const std::uint32_t flags = std::to_integer<std::uint32_t>(_stream[1]);
  if ((method & 0x0Fu) != 8 || (method >> 4) > 7 || ((method << 8) | flags) % 31 != 0)
  {
    return std::string("not a zlib stream of deflate");
  }
  if ((flags & 0x20u) != 0)
  {
    return std::string("a zlib stream with a preset dictionary");
  }
  // The output at its full size from the start, written through a pointer and cut to what was written at the end.
  _outBytes.resize(_expectedBytes);
  std::uint8_t* const out = _outBytes.data();
  std::size_t written = 0;
  BitReader reader(_stream.subspan(2));
  static const Huffman FIXED_LITERALS = FixedLiterals();
  static const Huffman FIXED_DISTANCES = FixedDistances();
  const auto blocks = [&]() -> std::optional<std::string>
  {
    std::uint32_t last = 0;
    while (last == 0)
    {
      std::uint32_t type = 0;
      if (!reader.Take(1, last) || !reader.Take(2, type))
      {
        return std::string("the deflate stream ends before its last block");
      }
      std::optional<std::string> fault;
      if (type == 0)
      {
        reader.ToByte();
        std::uint32_t length = 0;
        std::uint32_t complement = 0;
        if (!reader.Take(16, length) || !reader.Take(16, complement) || (length ^ 0xFFFFu) != complement)
        {
          return std::string("a stored block whose length does not check");
        }
        if (length > _expectedBytes - written)
        {
          return std::string("the deflate stream holds more than the image");
        }
        if (!reader.Bytes(length, out, written))
        {
          return std::string("a stored block runs past the stream");
        }
      }
      else if (type == 1)
      {
        fault = Codes(reader, out, written, _expectedBytes, FIXED_LITERALS, FIXED_DISTANCES);
      }
      else if (type == 2)
      {
        Huffman literals;
        Huffman distances;
        fault = Dynamic(reader, literals, distances);
        if (!fault.has_value())
        {
          fault = Codes(reader, out, written, _expectedBytes, literals, distances);
        }
      }
      else
      {
        return std::string("a deflate block of type 3, which deflate does not define");
      }
      if (fault.has_value())
      {
        return fault;
      }
    }
    return std::nullopt;
  };
  const std::optional<std::string> fault = blocks();
  _outBytes.resize(written);
  if (fault.has_value())
  {
    return fault;
  }
  if (_outBytes.size() != _expectedBytes)
  {
    return std::format("the deflate stream holds {} bytes and the image needs {}", _outBytes.size(), _expectedBytes);
  }
  reader.ToByte();
  const std::size_t checkAt = 2 + reader.ByteAt();
  if (checkAt + 4 > _stream.size())
  {
    return std::string("the zlib stream ends before its Adler-32");
  }
  if (BigEndian(_stream, checkAt) != Adler32(_outBytes))
  {
    return std::string("the zlib stream's Adler-32 does not check");
  }
  return std::nullopt;
}

namespace
{

[[nodiscard]] std::optional<std::string> DecodeInto(std::span<const std::byte> _bytes, std::uint32_t _mostPixels, PngImage& _outImage)
{
  if (_bytes.size() < SIGNATURE.size() || !std::equal(SIGNATURE.begin(), SIGNATURE.end(), _bytes.begin(), [](std::uint8_t _a, std::byte _b)
                                                      { return _a == std::to_integer<std::uint8_t>(_b); }))
  {
    return std::string("not a PNG: no PNG signature");
  }
  Header header;
  bool headed = false;
  bool ended = false;
  std::vector<std::byte> compressed;
  std::array<std::array<std::uint8_t, 4>, 256> palette = {};
  std::size_t paletteSize = 0;
  std::size_t at = SIGNATURE.size();
  while (!ended)
  {
    if (_bytes.size() - at < 12)
    {
      return std::string("the PNG ends before its IEND chunk");
    }
    const std::uint32_t length = BigEndian(_bytes, at);
    if (length > CHUNK_LIMIT || length > _bytes.size() - at - 12)
    {
      return std::string("a chunk runs past the end of the PNG");
    }
    const std::span<const std::byte> typed = _bytes.subspan(at + 4, 4 + static_cast<std::size_t>(length));
    const std::span<const std::byte> data = typed.subspan(4);
    if (Crc32(typed) != BigEndian(_bytes, at + 8 + length))
    {
      return std::string("a chunk's CRC does not check");
    }
    const std::string type(reinterpret_cast<const char*>(typed.data()), 4);
    at += 12 + static_cast<std::size_t>(length);
    if (!headed && type != "IHDR")
    {
      return std::string("the PNG does not begin with IHDR");
    }
    if (type == "IHDR")
    {
      if (headed)
      {
        return std::string("two IHDR chunks");
      }
      if (auto fault = ReadHeader(data, _mostPixels, header))
      {
        return fault;
      }
      headed = true;
    }
    else if (type == "PLTE")
    {
      if (length % 3 != 0 || length == 0 || length / 3 > 256)
      {
        return std::string("a PLTE chunk that is no palette");
      }
      paletteSize = length / 3;
      for (std::size_t entry = 0; entry < paletteSize; ++entry)
      {
        palette[entry] = {std::to_integer<std::uint8_t>(data[entry * 3]), std::to_integer<std::uint8_t>(data[entry * 3 + 1]),
                          std::to_integer<std::uint8_t>(data[entry * 3 + 2]), 255};
      }
    }
    else if (type == "tRNS")
    {
      // A palette's alpha; a grey or RGB image's one transparent colour is passed over, as the game draws no
      // transparency (ADR-079).
      if (header.color == PALETTE)
      {
        if (length > paletteSize)
        {
          return std::string("a tRNS chunk longer than the palette");
        }
        for (std::size_t entry = 0; entry < length; ++entry)
        {
          palette[entry][3] = std::to_integer<std::uint8_t>(data[entry]);
        }
      }
    }
    else if (type == "IDAT")
    {
      compressed.insert(compressed.end(), data.begin(), data.end());
    }
    else if (type == "IEND")
    {
      ended = true;
    }
    else if ((std::to_integer<std::uint8_t>(typed[0]) & 0x20u) == 0)
    {
      return std::format("a critical chunk '{}' this reader does not know", type);
    }
  }
  if (header.color == PALETTE && paletteSize == 0)
  {
    return std::string("a palette image with no PLTE chunk");
  }
  if (compressed.empty())
  {
    return std::string("a PNG with no IDAT chunk");
  }

  // Each row is a filter byte and its bytes; a pixel's bytes, rounded up to one for less than a byte, are what a filter
  // steps back by.
  const std::size_t bitsPerPixel = header.channels * header.depth;
  const std::size_t rowBytes = (static_cast<std::size_t>(header.width) * bitsPerPixel + 7) / 8;
  const std::size_t step = std::max<std::size_t>(1, bitsPerPixel / 8);
  std::vector<std::uint8_t> raw;
  if (auto fault = InflateZlib(compressed, (rowBytes + 1) * header.height, raw))
  {
    return std::format("the image data: {}", *fault);
  }
  std::vector<std::uint8_t> previous(rowBytes, 0);
  std::vector<std::uint8_t> row(rowBytes, 0);
  _outImage.width = header.width;
  _outImage.height = header.height;
  _outImage.rgba.assign(static_cast<std::size_t>(header.width) * header.height * 4, 0);
  for (std::uint32_t y = 0; y < header.height; ++y)
  {
    const std::uint8_t* line = raw.data() + static_cast<std::size_t>(y) * (rowBytes + 1);
    const std::uint8_t filter = line[0];
    // The rows through pointers, every index within rowBytes: an indexed vector's own checks, a byte at a time, were most
    // of a Debug load (ADR-081).
    std::uint8_t* const current = row.data();
    const std::uint8_t* const above = previous.data();
    for (std::size_t x = 0; x < rowBytes; ++x)
    {
      const int left = x >= step ? current[x - step] : 0;
      const int up = above[x];
      const int upLeft = x >= step ? above[x - step] : 0;
      int value = line[1 + x];
      switch (filter)
      {
      case 0:
        break;
      case 1:
        value += left;
        break;
      case 2:
        value += up;
        break;
      case 3:
        value += (left + up) / 2;
        break;
      case 4:
        value += Paeth(left, up, upLeft);
        break;
      default:
        return std::format("row {} has filter {}, which PNG does not define", y, filter);
      }
      current[x] = static_cast<std::uint8_t>(value & 0xFF);
    }
    std::uint8_t* out = _outImage.rgba.data() + static_cast<std::size_t>(y) * header.width * 4;
    for (std::uint32_t x = 0; x < header.width; ++x)
    {
      std::array<std::uint8_t, 4> pixel = {0, 0, 0, 255};
      if (header.color == PALETTE)
      {
        const std::size_t bit = static_cast<std::size_t>(x) * header.depth;
        const std::uint32_t index = (current[bit / 8] >> (8 - header.depth - bit % 8)) & ((1u << header.depth) - 1u);
        if (index >= paletteSize)
        {
          return std::format("a pixel names palette entry {} of {}", index, paletteSize);
        }
        pixel = palette[index];
      }
      else
      {
        // A 16-bit sample, big-endian, taken to the nearest of 8 bits: v / 257, rounded.
        const auto sample = [&](std::size_t _channel) -> std::uint8_t
        {
          if (header.depth == 8)
          {
            return current[static_cast<std::size_t>(x) * header.channels + _channel];
          }
          const std::size_t byte = (static_cast<std::size_t>(x) * header.channels + _channel) * 2;
          const std::uint32_t wide = (static_cast<std::uint32_t>(current[byte]) << 8) | current[byte + 1];
          return static_cast<std::uint8_t>((wide + 128) / 257);
        };
        switch (header.color)
        {
        case GRAY:
          pixel = {sample(0), sample(0), sample(0), 255};
          break;
        case GRAY_ALPHA:
          pixel = {sample(0), sample(0), sample(0), sample(1)};
          break;
        case RGB:
          pixel = {sample(0), sample(1), sample(2), 255};
          break;
        default:
          pixel = {sample(0), sample(1), sample(2), sample(3)};
          break;
        }
      }
      std::memcpy(out + static_cast<std::size_t>(x) * 4, pixel.data(), 4);
    }
    std::swap(previous, row);
  }
  return std::nullopt;
}

} // namespace

std::optional<std::string> DecodePng(std::span<const std::byte> _bytes, std::uint32_t _mostPixels, PngImage& _outImage)
{
  _outImage = PngImage{};
  std::optional<std::string> fault = DecodeInto(_bytes, _mostPixels, _outImage);
  if (fault.has_value())
  {
    // A file refused leaves no half of an image behind.
    _outImage = PngImage{};
  }
  return fault;
}

namespace
{

/// The bits of a stream written least significant first, as deflate packs them.
class BitWriter
{
public:
  void Put(std::uint32_t _value, int _count)
  {
    m_buffer |= static_cast<std::uint64_t>(_value) << m_held;
    m_held += _count;
    while (m_held >= 8)
    {
      m_bytes.push_back(static_cast<std::byte>(m_buffer & 0xFFu));
      m_buffer >>= 8;
      m_held -= 8;
    }
  }

  /// A Huffman code, sent from its highest bit.
  void PutCode(std::uint32_t _code, int _length)
  {
    std::uint32_t reversed = 0;
    for (int bit = 0; bit < _length; ++bit)
    {
      reversed |= ((_code >> bit) & 1u) << (_length - 1 - bit);
    }
    Put(reversed, _length);
  }

  [[nodiscard]] std::vector<std::byte> Finish()
  {
    if (m_held > 0)
    {
      m_bytes.push_back(static_cast<std::byte>(m_buffer & 0xFFu));
    }
    return std::move(m_bytes);
  }

private:
  std::vector<std::byte> m_bytes;
  std::uint64_t m_buffer = 0;
  int m_held = 0;
};

/// A literal or a length's symbol in deflate's fixed code.
void PutFixed(BitWriter& _writer, int _symbol)
{
  if (_symbol < 144)
  {
    _writer.PutCode(static_cast<std::uint32_t>(0x30 + _symbol), 8);
  }
  else if (_symbol < 256)
  {
    _writer.PutCode(static_cast<std::uint32_t>(0x190 + _symbol - 144), 9);
  }
  else if (_symbol < 280)
  {
    _writer.PutCode(static_cast<std::uint32_t>(_symbol - 256), 7);
  }
  else
  {
    _writer.PutCode(static_cast<std::uint32_t>(0xC0 + _symbol - 280), 8);
  }
}

/// _data as a zlib stream: one block of the fixed code, its matches found by a hash of three bytes over a 32 KiB window.
[[nodiscard]] std::vector<std::byte> DeflateFixed(std::span<const std::uint8_t> _data)
{
  constexpr std::size_t WINDOW = 32'768;
  constexpr std::size_t HASH_SIZE = 1u << 15;
  constexpr std::size_t MAX_LENGTH = 258;
  constexpr int CHAIN = 16;
  BitWriter writer;
  writer.Put(0x78, 8);
  writer.Put(0x01, 8);
  writer.Put(1, 1); // the last block
  writer.Put(1, 2); // of the fixed code
  std::vector<std::int64_t> head(HASH_SIZE, -1);
  std::vector<std::int64_t> chain(_data.size(), -1);
  const auto hash = [&](std::size_t _at)
  {
    return ((static_cast<std::size_t>(_data[_at]) << 10) ^ (static_cast<std::size_t>(_data[_at + 1]) << 5) ^ _data[_at + 2]) &
           (HASH_SIZE - 1);
  };
  std::size_t at = 0;
  while (at < _data.size())
  {
    std::size_t bestLength = 0;
    std::size_t bestDistance = 0;
    if (at + 3 <= _data.size())
    {
      const std::size_t key = hash(at);
      std::int64_t candidate = head[key];
      for (int tries = 0; tries < CHAIN && candidate >= 0 && at - static_cast<std::size_t>(candidate) <= WINDOW; ++tries)
      {
        const auto from = static_cast<std::size_t>(candidate);
        std::size_t length = 0;
        const std::size_t most = std::min(MAX_LENGTH, _data.size() - at);
        while (length < most && _data[from + length] == _data[at + length])
        {
          ++length;
        }
        if (length > bestLength)
        {
          bestLength = length;
          bestDistance = at - from;
        }
        candidate = chain[from];
      }
      chain[at] = head[key];
      head[key] = static_cast<std::int64_t>(at);
    }
    if (bestLength < 3)
    {
      PutFixed(writer, _data[at]);
      ++at;
      continue;
    }
    std::size_t code = 0;
    while (code + 1 < LENGTH_BASE.size() && LENGTH_BASE[code + 1] <= bestLength)
    {
      ++code;
    }
    PutFixed(writer, static_cast<int>(257 + code));
    writer.Put(static_cast<std::uint32_t>(bestLength - LENGTH_BASE[code]), LENGTH_EXTRA[code]);
    std::size_t distanceCode = 0;
    while (distanceCode + 1 < DISTANCE_BASE.size() && DISTANCE_BASE[distanceCode + 1] <= bestDistance)
    {
      ++distanceCode;
    }
    writer.PutCode(static_cast<std::uint32_t>(distanceCode), 5);
    writer.Put(static_cast<std::uint32_t>(bestDistance - DISTANCE_BASE[distanceCode]), DISTANCE_EXTRA[distanceCode]);
    // The matched bytes join the hash, so later matches can start inside them.
    for (std::size_t inside = 1; inside < bestLength && at + inside + 3 <= _data.size(); ++inside)
    {
      const std::size_t key = hash(at + inside);
      chain[at + inside] = head[key];
      head[key] = static_cast<std::int64_t>(at + inside);
    }
    at += bestLength;
  }
  PutFixed(writer, END_OF_BLOCK);
  std::vector<std::byte> stream = writer.Finish();
  const std::uint32_t adler = Adler32(_data);
  for (int shift = 24; shift >= 0; shift -= 8)
  {
    stream.push_back(static_cast<std::byte>((adler >> shift) & 0xFFu));
  }
  return stream;
}

void PutChunk(std::vector<std::byte>& _out, std::string_view _type, std::span<const std::byte> _data)
{
  const auto length = static_cast<std::uint32_t>(_data.size());
  for (int shift = 24; shift >= 0; shift -= 8)
  {
    _out.push_back(static_cast<std::byte>((length >> shift) & 0xFFu));
  }
  const std::size_t typedAt = _out.size();
  for (const char letter : _type)
  {
    _out.push_back(static_cast<std::byte>(letter));
  }
  _out.insert(_out.end(), _data.begin(), _data.end());
  const std::uint32_t crc = Crc32(std::span(_out).subspan(typedAt));
  for (int shift = 24; shift >= 0; shift -= 8)
  {
    _out.push_back(static_cast<std::byte>((crc >> shift) & 0xFFu));
  }
}

} // namespace

std::vector<std::byte> EncodePng(const PngImage& _image)
{
  std::vector<std::byte> out;
  out.reserve(_image.rgba.size() / 2);
  for (const std::uint8_t letter : SIGNATURE)
  {
    out.push_back(static_cast<std::byte>(letter));
  }
  std::array<std::byte, 13> header = {};
  for (int shift = 24, at = 0; shift >= 0; shift -= 8, ++at)
  {
    header[static_cast<std::size_t>(at)] = static_cast<std::byte>((_image.width >> shift) & 0xFFu);
    header[static_cast<std::size_t>(at) + 4] = static_cast<std::byte>((_image.height >> shift) & 0xFFu);
  }
  header[8] = std::byte{8};
  header[9] = std::byte{RGBA};
  PutChunk(out, "IHDR", header);
  // Each row filtered by Paeth against the row above.
  const std::size_t rowBytes = static_cast<std::size_t>(_image.width) * 4;
  std::vector<std::uint8_t> filtered;
  filtered.reserve((rowBytes + 1) * _image.height);
  for (std::uint32_t y = 0; y < _image.height; ++y)
  {
    filtered.push_back(4);
    const std::uint8_t* row = _image.rgba.data() + static_cast<std::size_t>(y) * rowBytes;
    const std::uint8_t* above = y > 0 ? row - rowBytes : nullptr;
    for (std::size_t x = 0; x < rowBytes; ++x)
    {
      const int left = x >= 4 ? row[x - 4] : 0;
      const int up = above != nullptr ? above[x] : 0;
      const int upLeft = above != nullptr && x >= 4 ? above[x - 4] : 0;
      filtered.push_back(static_cast<std::uint8_t>((row[x] - Paeth(left, up, upLeft)) & 0xFF));
    }
  }
  PutChunk(out, "IDAT", DeflateFixed(filtered));
  PutChunk(out, "IEND", {});
  return out;
}

} // namespace NeuronClient
