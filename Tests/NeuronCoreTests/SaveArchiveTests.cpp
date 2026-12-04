#include "pch.h"

#include "SaveArchive.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronCoreTests
{

namespace
{

enum class Shade : std::uint8_t
{
  Light,
  Dark
};

struct Sample
{
  std::int8_t tiny = 0;
  std::uint16_t word = 0;
  std::int32_t medium = 0;
  std::int64_t large = 0;
  std::uint64_t huge = 0;
  bool flag = false;
  double real = 0.0;
  std::string text;
  Shade shade = Shade::Light;

  void Serialize(NeuronCore::SaveArchive& _archive)
  {
    _archive.Value(tiny);
    _archive.Value(word);
    _archive.Value(medium);
    _archive.Value(large);
    _archive.Value(huge);
    _archive.Value(flag);
    _archive.Value(real);
    _archive.Value(text);
    _archive.Value(shade);
  }

  [[nodiscard]] friend bool operator==(const Sample&, const Sample&) = default;
};

[[nodiscard]] Sample MakeSample()
{
  return {-5, 0xBEEF, -123456789, -9'000'000'000'000LL, 0xFEDCBA9876543210ULL, true, -0.1, "Vector:Zero, Halla", Shade::Dark};
}

} // namespace

TEST_CLASS(SaveArchiveTests)
{
public:
  TEST_METHOD(ARoundTripLeavesEveryFieldUnchanged)
  {
    Sample original = MakeSample();
    auto writer = NeuronCore::SaveArchive::ForWriting();
    original.Serialize(writer);

    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    Sample restored;
    restored.Serialize(reader);

    Assert::IsTrue(reader.IsGood());
    Assert::IsTrue(reader.AtEnd());
    Assert::IsTrue(restored == original);
  }

  TEST_METHOD(IntegersAreLittleEndianAtTheirWidth)
  {
    auto writer = NeuronCore::SaveArchive::ForWriting();
    std::uint32_t value = 0x01020304;
    writer.Value(value);

    const std::vector<std::byte>& bytes = writer.Bytes();
    Assert::AreEqual(std::size_t{4}, bytes.size());
    Assert::IsTrue(bytes[0] == std::byte{0x04} && bytes[1] == std::byte{0x03} && bytes[2] == std::byte{0x02} &&
                   bytes[3] == std::byte{0x01});
  }

  TEST_METHOD(ReadingPastTheEndFailsAndLeavesTheField)
  {
    auto writer = NeuronCore::SaveArchive::ForWriting();
    std::uint16_t two = 7;
    writer.Value(two);

    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    std::uint32_t four = 99;
    reader.Value(four);
    Assert::IsFalse(reader.IsGood());
    Assert::AreEqual(99u, four);
  }

  TEST_METHOD(ABooleanOtherThanZeroOrOneFails)
  {
    auto writer = NeuronCore::SaveArchive::ForWriting();
    std::uint8_t two = 2;
    writer.Value(two);

    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    bool flag = false;
    reader.Value(flag);
    Assert::IsFalse(reader.IsGood());
  }

  TEST_METHOD(AnImplausibleCountFails)
  {
    auto writer = NeuronCore::SaveArchive::ForWriting();
    std::uint64_t count = 1'000'000;
    writer.Count(count, 8);

    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    std::uint64_t read = 0;
    reader.Count(read, 8);
    Assert::IsFalse(reader.IsGood());
  }

  TEST_METHOD(AStringLongerThanTheArchiveFails)
  {
    auto writer = NeuronCore::SaveArchive::ForWriting();
    std::uint32_t length = 50;
    writer.Value(length);

    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    std::string text;
    reader.Value(text);
    Assert::IsFalse(reader.IsGood());
  }

  TEST_METHOD(ExpectFailsOnAnotherValue)
  {
    auto writer = NeuronCore::SaveArchive::ForWriting();
    writer.Expect(0x12345678);

    auto matching = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    matching.Expect(0x12345678);
    Assert::IsTrue(matching.IsGood());

    auto other = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    other.Expect(0x12345679);
    Assert::IsFalse(other.IsGood());
  }

  // FNV-1a 64 of nothing is its offset basis, and of "a" is the published test vector.
  TEST_METHOD(ContentHashIsFnv1a)
  {
    Assert::AreEqual(std::uint64_t{14695981039346656037ULL}, NeuronCore::SaveArchive::ForWriting().ContentHash());

    auto writer = NeuronCore::SaveArchive::ForWriting();
    std::uint8_t letter = 'a';
    writer.Value(letter);
    Assert::AreEqual(std::uint64_t{0xAF63DC4C8601EC8CULL}, writer.ContentHash());
  }

  TEST_METHOD(AFileRoundTripKeepsTheBytesAndReplacesTheOldFile)
  {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroSaveArchiveTests";
    std::filesystem::create_directories(folder);
    const std::filesystem::path path = folder / L"Run.sav";

    auto first = NeuronCore::SaveArchive::ForWriting();
    std::uint64_t old = 1;
    first.Value(old);
    Assert::IsTrue(first.WriteToFile(path));

    Sample original = MakeSample();
    auto second = NeuronCore::SaveArchive::ForWriting();
    original.Serialize(second);
    Assert::IsTrue(second.WriteToFile(path));

    std::optional<NeuronCore::SaveArchive> read = NeuronCore::SaveArchive::ReadFromFile(path);
    if (!read.has_value())
    {
      throw std::logic_error("The save that was just written could not be read.");
    }
    Assert::IsTrue(read->Bytes() == second.Bytes());

    Sample restored;
    restored.Serialize(*read);
    Assert::IsTrue(read->IsGood() && read->AtEnd() && restored == original);

    std::filesystem::remove_all(folder);
  }

  TEST_METHOD(AMissingFileReadsAsNothing)
  {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / L"VectorZeroNoSuchFolder" / L"Run.sav";
    Assert::IsFalse(NeuronCore::SaveArchive::ReadFromFile(path).has_value());
  }
};

} // namespace NeuronCoreTests
