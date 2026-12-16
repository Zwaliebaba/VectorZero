#include "pch.h"

#include "Json.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <utility>

namespace NeuronClient
{

namespace
{

class Reader
{
public:
  explicit Reader(std::string_view _text) noexcept
    : m_text(_text)
  {
  }

  [[nodiscard]] std::optional<JsonFault> Document(JsonValue& _outValue)
  {
    SkipBlanks();
    if (auto fault = Value(_outValue, 0))
    {
      return fault;
    }
    SkipBlanks();
    if (m_at != m_text.size())
    {
      return Fault("text after the value");
    }
    return std::nullopt;
  }

private:
  [[nodiscard]] JsonFault Fault(std::string_view _message) const
  {
    return JsonFault{m_at, std::string(_message)};
  }

  void SkipBlanks() noexcept
  {
    while (m_at < m_text.size() && (m_text[m_at] == ' ' || m_text[m_at] == '\t' || m_text[m_at] == '\n' || m_text[m_at] == '\r'))
    {
      ++m_at;
    }
  }

  [[nodiscard]] bool Word(std::string_view _word) noexcept
  {
    if (m_text.substr(m_at, _word.size()) == _word)
    {
      m_at += _word.size();
      return true;
    }
    return false;
  }

  [[nodiscard]] std::optional<JsonFault> Value(JsonValue& _outValue, std::size_t _depth)
  {
    if (m_at >= m_text.size())
    {
      return Fault("the text ends where a value should be");
    }
    const char first = m_text[m_at];
    if (first == '{' || first == '[')
    {
      if (_depth >= JSON_DEPTH)
      {
        return Fault("nested too deep");
      }
      return first == '{' ? Object(_outValue, _depth + 1) : Array(_outValue, _depth + 1);
    }
    if (first == '"')
    {
      _outValue.kind = JsonKind::String;
      return String(_outValue.text);
    }
    if (Word("true") || Word("false"))
    {
      _outValue.kind = JsonKind::Boolean;
      _outValue.boolean = first == 't';
      return std::nullopt;
    }
    if (Word("null"))
    {
      _outValue.kind = JsonKind::Null;
      return std::nullopt;
    }
    return Number(_outValue);
  }

  [[nodiscard]] std::optional<JsonFault> Number(JsonValue& _outValue)
  {
    const std::size_t begin = m_at;
    const auto digits = [&]
    {
      const std::size_t from = m_at;
      while (m_at < m_text.size() && m_text[m_at] >= '0' && m_text[m_at] <= '9')
      {
        ++m_at;
      }
      return m_at > from;
    };
    bool integer = true;
    if (m_at < m_text.size() && m_text[m_at] == '-')
    {
      ++m_at;
    }
    const std::size_t whole = m_at;
    if (!digits() || (m_text[whole] == '0' && m_at - whole > 1))
    {
      m_at = begin;
      return Fault("not a value");
    }
    if (m_at < m_text.size() && m_text[m_at] == '.')
    {
      ++m_at;
      integer = false;
      if (!digits())
      {
        return Fault("a number with no digits after its point");
      }
    }
    if (m_at < m_text.size() && (m_text[m_at] == 'e' || m_text[m_at] == 'E'))
    {
      ++m_at;
      integer = false;
      if (m_at < m_text.size() && (m_text[m_at] == '+' || m_text[m_at] == '-'))
      {
        ++m_at;
      }
      if (!digits())
      {
        return Fault("a number with no digits in its exponent");
      }
    }
    double value = 0.0;
    const auto [end, error] = std::from_chars(m_text.data() + begin, m_text.data() + m_at, value);
    if (error != std::errc{} || end != m_text.data() + m_at || !std::isfinite(value))
    {
      m_at = begin;
      return Fault("a number that is not finite as a double");
    }
    _outValue.kind = JsonKind::Number;
    _outValue.number = value;
    _outValue.integer = integer;
    return std::nullopt;
  }

  [[nodiscard]] std::optional<std::uint32_t> Hex4() noexcept
  {
    if (m_at + 4 > m_text.size())
    {
      return std::nullopt;
    }
    std::uint32_t value = 0;
    const auto [end, error] = std::from_chars(m_text.data() + m_at, m_text.data() + m_at + 4, value, 16);
    if (error != std::errc{} || end != m_text.data() + m_at + 4)
    {
      return std::nullopt;
    }
    m_at += 4;
    return value;
  }

  static void PutUtf8(std::string& _text, std::uint32_t _code)
  {
    if (_code < 0x80)
    {
      _text += static_cast<char>(_code);
    }
    else if (_code < 0x800)
    {
      _text += static_cast<char>(0xC0 | (_code >> 6));
      _text += static_cast<char>(0x80 | (_code & 0x3F));
    }
    else if (_code < 0x10000)
    {
      _text += static_cast<char>(0xE0 | (_code >> 12));
      _text += static_cast<char>(0x80 | ((_code >> 6) & 0x3F));
      _text += static_cast<char>(0x80 | (_code & 0x3F));
    }
    else
    {
      _text += static_cast<char>(0xF0 | (_code >> 18));
      _text += static_cast<char>(0x80 | ((_code >> 12) & 0x3F));
      _text += static_cast<char>(0x80 | ((_code >> 6) & 0x3F));
      _text += static_cast<char>(0x80 | (_code & 0x3F));
    }
  }

  [[nodiscard]] std::optional<JsonFault> String(std::string& _outText)
  {
    ++m_at; // the opening quote
    _outText.clear();
    while (m_at < m_text.size())
    {
      const char next = m_text[m_at];
      if (next == '"')
      {
        ++m_at;
        return std::nullopt;
      }
      if (static_cast<unsigned char>(next) < 0x20)
      {
        return Fault("a control character in a string");
      }
      if (next != '\\')
      {
        _outText += next;
        ++m_at;
        continue;
      }
      ++m_at;
      if (m_at >= m_text.size())
      {
        break;
      }
      const char escape = m_text[m_at++];
      switch (escape)
      {
      case '"':
      case '\\':
      case '/':
        _outText += escape;
        break;
      case 'b':
        _outText += '\b';
        break;
      case 'f':
        _outText += '\f';
        break;
      case 'n':
        _outText += '\n';
        break;
      case 'r':
        _outText += '\r';
        break;
      case 't':
        _outText += '\t';
        break;
      case 'u':
      {
        std::optional<std::uint32_t> code = Hex4();
        if (!code.has_value())
        {
          return Fault("a \\u escape without four hex digits");
        }
        if (*code >= 0xD800 && *code < 0xDC00 && Word("\\u"))
        {
          const std::optional<std::uint32_t> low = Hex4();
          if (!low.has_value() || *low < 0xDC00 || *low >= 0xE000)
          {
            return Fault("a surrogate pair that is not one");
          }
          code = 0x10000 + ((*code - 0xD800) << 10) + (*low - 0xDC00);
        }
        PutUtf8(_outText, *code);
        break;
      }
      default:
        return Fault("an unknown escape in a string");
      }
    }
    return Fault("a string that does not end");
  }

  [[nodiscard]] std::optional<JsonFault> Array(JsonValue& _outValue, std::size_t _depth)
  {
    ++m_at;
    _outValue.kind = JsonKind::Array;
    SkipBlanks();
    if (m_at < m_text.size() && m_text[m_at] == ']')
    {
      ++m_at;
      return std::nullopt;
    }
    for (;;)
    {
      SkipBlanks();
      JsonValue item;
      if (auto fault = Value(item, _depth))
      {
        return fault;
      }
      _outValue.items.push_back(std::move(item));
      SkipBlanks();
      if (m_at < m_text.size() && m_text[m_at] == ',')
      {
        ++m_at;
        continue;
      }
      if (m_at < m_text.size() && m_text[m_at] == ']')
      {
        ++m_at;
        return std::nullopt;
      }
      return Fault("an array that is not closed");
    }
  }

  [[nodiscard]] std::optional<JsonFault> Object(JsonValue& _outValue, std::size_t _depth)
  {
    ++m_at;
    _outValue.kind = JsonKind::Object;
    SkipBlanks();
    if (m_at < m_text.size() && m_text[m_at] == '}')
    {
      ++m_at;
      return std::nullopt;
    }
    for (;;)
    {
      SkipBlanks();
      if (m_at >= m_text.size() || m_text[m_at] != '"')
      {
        return Fault("an object's key is not a string");
      }
      std::string key;
      if (auto fault = String(key))
      {
        return fault;
      }
      SkipBlanks();
      if (m_at >= m_text.size() || m_text[m_at] != ':')
      {
        return Fault("no colon after an object's key");
      }
      ++m_at;
      SkipBlanks();
      JsonValue item;
      if (auto fault = Value(item, _depth))
      {
        return fault;
      }
      // A key written twice keeps its last value, as most readers do.
      const auto known = std::ranges::find(_outValue.keys, key);
      if (known != _outValue.keys.end())
      {
        _outValue.items[static_cast<std::size_t>(known - _outValue.keys.begin())] = std::move(item);
      }
      else
      {
        _outValue.keys.push_back(std::move(key));
        _outValue.items.push_back(std::move(item));
      }
      SkipBlanks();
      if (m_at < m_text.size() && m_text[m_at] == ',')
      {
        ++m_at;
        continue;
      }
      if (m_at < m_text.size() && m_text[m_at] == '}')
      {
        ++m_at;
        return std::nullopt;
      }
      return Fault("an object that is not closed");
    }
  }

  std::string_view m_text;
  std::size_t m_at = 0;
};

} // namespace

const JsonValue* JsonValue::Find(std::string_view _key) const noexcept
{
  if (kind != JsonKind::Object)
  {
    return nullptr;
  }
  for (std::size_t at = 0; at < keys.size(); ++at)
  {
    if (keys[at] == _key)
    {
      return &items[at];
    }
  }
  return nullptr;
}

std::optional<std::size_t> JsonValue::Size() const noexcept
{
  // Below 2^53 every integer is exact in a double.
  constexpr double LARGEST = 9'007'199'254'740'992.0;
  if (kind != JsonKind::Number || !integer || number < 0.0 || number >= LARGEST)
  {
    return std::nullopt;
  }
  return static_cast<std::size_t>(number);
}

std::optional<JsonFault> ParseJson(std::string_view _text, JsonValue& _outValue)
{
  _outValue = {};
  Reader reader(_text);
  JsonValue value;
  if (auto fault = reader.Document(value))
  {
    return fault;
  }
  _outValue = std::move(value);
  return std::nullopt;
}

} // namespace NeuronClient
