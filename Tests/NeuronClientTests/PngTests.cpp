#include "pch.h"

#include "Png.h"
#include "PngCorpus.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronClientTests
{

namespace
{

[[nodiscard]] std::span<const std::byte> Bytes(std::span<const std::uint8_t> _bytes)
{
  return std::as_bytes(_bytes);
}

[[nodiscard]] std::wstring Wide(std::string_view _text)
{
  return {_text.begin(), _text.end()};
}

} // namespace

// ADR-079: our own PNG reader and its inflate, held to files made by Python's zlib (Tools/StationModels/MakePngCorpus.py),
// good and bad on purpose; and our own writer, read back.
TEST_CLASS(PngTests)
{
public:
  TEST_METHOD(EveryFileOfTheCorpusReadsAsItShouldOrIsRefusedWithItsReason)
  {
    for (const PngCorpus::Case& file : PngCorpus::CASES)
    {
      NeuronClient::PngImage image;
      const std::optional<std::string> fault = NeuronClient::DecodePng(Bytes(file.png), 2048, image);
      const std::wstring name = Wide(file.name);
      if (file.refusal.empty())
      {
        Assert::IsFalse(fault.has_value(), (name + L": " + Wide(fault.value_or(std::string{}))).c_str());
        Assert::AreEqual(file.width, image.width, name.c_str());
        Assert::AreEqual(file.height, image.height, name.c_str());
        Assert::IsTrue(std::ranges::equal(file.rgba, image.rgba), name.c_str());
      }
      else
      {
        Assert::IsTrue(fault.has_value(), (name + L" was read").c_str());
        Assert::IsTrue(fault.value_or(std::string{}).find(file.refusal) != std::string::npos,
                       (name + L": " + Wide(fault.value_or(std::string{}))).c_str());
        Assert::IsTrue(image.rgba.empty(), name.c_str());
      }
    }
  }

  TEST_METHOD(AnImageWiderOrTallerThanAskedIsRefusedBeforeItIsRead)
  {
    const PngCorpus::Case& big = PngCorpus::CASES[3];
    Assert::AreEqual(std::string_view("rgba8"), big.name);
    NeuronClient::PngImage image;
    const std::optional<std::string> fault = NeuronClient::DecodePng(Bytes(big.png), 16, image);
    Assert::IsTrue(fault.value_or(std::string{}).find("32 x 32 pixels, over the 16") != std::string::npos);
  }

  TEST_METHOD(OurOwnWriterIsReadBackToTheByte)
  {
    // A pattern with long runs and noise, so that the writer's matches and its literals are both tried.
    NeuronClient::PngImage made;
    made.width = 97;
    made.height = 61;
    made.rgba.resize(static_cast<std::size_t>(made.width) * made.height * 4);
    std::uint32_t noise = 12'345;
    for (std::size_t at = 0; at < made.rgba.size(); ++at)
    {
      noise = noise * 1'103'515'245u + 12'345u;
      const std::size_t pixel = at / 4;
      made.rgba[at] = (pixel / made.width) % 8 < 4 ? static_cast<std::uint8_t>(pixel % 7 * 30) : static_cast<std::uint8_t>(noise >> 24);
    }
    const std::vector<std::byte> png = NeuronClient::EncodePng(made);
    NeuronClient::PngImage read;
    Assert::IsFalse(NeuronClient::DecodePng(png, 2048, read).has_value());
    Assert::AreEqual(made.width, read.width);
    Assert::AreEqual(made.height, read.height);
    Assert::IsTrue(made.rgba == read.rgba);
  }

  TEST_METHOD(InflateHoldsTheStreamToTheSizeItIsAskedFor)
  {
    // A stored block of three bytes, "abc", and its Adler-32.
    const std::vector<std::uint8_t> stream = {0x78, 0x01, 0x01, 0x03, 0x00, 0xfc, 0xff, 'a', 'b', 'c', 0x02, 0x4d, 0x01, 0x27};
    std::vector<std::uint8_t> out;
    Assert::IsFalse(NeuronClient::InflateZlib(Bytes(stream), 3, out).has_value());
    Assert::IsTrue(out == std::vector<std::uint8_t>{'a', 'b', 'c'});
    Assert::IsTrue(NeuronClient::InflateZlib(Bytes(stream), 2, out).value_or(std::string{}).find("more than the image") !=
                   std::string::npos);
    Assert::IsTrue(NeuronClient::InflateZlib(Bytes(stream), 4, out).value_or(std::string{}).find("needs 4") != std::string::npos);
  }
};

} // namespace NeuronClientTests
