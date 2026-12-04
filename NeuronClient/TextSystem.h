#pragma once

#include "WindowsHeaders.h"

#include <dwrite_2.h>
#include <wrl/client.h>

#include "AtlasPacker.h"
#include "DrawList.h"
#include "Geometry.h"
#include "TextStyle.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace NeuronClient
{

/// A glyph rasterised this frame that is not in the GPU's atlas yet: its coverage, one byte per
/// texel, row after row, to be copied to its slot.
struct GlyphUpload
{
  AtlasSlot slot;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::size_t firstByte = 0; // into PendingPixels()
};

/// Text, from DirectWrite to glyph quads (MvpPlan 3.9; ADR-007). DirectWrite lays the text out and
/// wraps it, a text renderer of our own collects the glyph runs it produces, and each glyph not yet
/// in the atlas is rasterised by DirectWrite's glyph-run analysis to grayscale coverage and packed
/// into an R8 atlas. Every size is in pixels: a DIP here is one pixel, because the interface kit has
/// already turned millimetres into pixels.
///
/// The font is Segoe UI, which ships with Windows.
class TextSystem
{
public:
  static constexpr std::uint32_t ATLAS_TEXELS = 2048;
  static constexpr std::uint32_t ATLAS_GAP_TEXELS = 1;
  static constexpr std::uint32_t SUBPIXEL_STEPS = 4; // horizontal positions a glyph is rasterised at

  TextSystem();
  ~TextSystem() noexcept;

  TextSystem(const TextSystem&) = delete;
  TextSystem& operator=(const TextSystem&) = delete;
  TextSystem(TextSystem&&) = delete;
  TextSystem& operator=(TextSystem&&) = delete;

  [[nodiscard]] bool Create() noexcept;

  /// Starts a frame: layouts not used in the frame before are let go.
  void NextFrame();

  /// The size of _text laid out in _style and wrapped at _maxWidthPixels.
  [[nodiscard]] Size Measure(std::wstring_view _text, const TextStyle& _style, float _maxWidthPixels);

  /// Lays out every item and turns it into glyph quads. _outFirstGlyph receives, for each item, the
  /// index of its first glyph, and one more entry at the end, so that the glyphs of items [a, b) are
  /// [_outFirstGlyph[a], _outFirstGlyph[b]). Glyphs that were not in the atlas are listed in
  /// Uploads() until the next Build.
  void Build(std::span<const TextItem> _items, std::vector<GlyphInstance>& _outGlyphs, std::vector<std::size_t>& _outFirstGlyph);

  [[nodiscard]] const std::vector<GlyphUpload>& Uploads() const noexcept
  {
    return m_uploads;
  }
  [[nodiscard]] const std::vector<std::uint8_t>& PendingPixels() const noexcept
  {
    return m_pendingPixels;
  }

  /// Called by the glyph-run collector for each run DirectWrite draws.
  void AddGlyphRun(float _baselineX, float _baselineY, const DWRITE_GLYPH_RUN& _run, const std::array<float, 4>& _color);

private:
  struct LayoutKey
  {
    std::wstring text;
    TextStyle style;
    std::int32_t widthQuarterPixels = 0;

    [[nodiscard]] friend bool operator==(const LayoutKey&, const LayoutKey&) noexcept = default;
  };
  struct LayoutKeyHash
  {
    [[nodiscard]] std::size_t operator()(const LayoutKey& _key) const noexcept;
  };

  struct GlyphKey
  {
    IDWriteFontFace* face = nullptr;
    std::uint16_t index = 0;
    std::uint8_t subpixel = 0;
    std::int32_t emSixtyFourths = 0;
    bool sideways = false;

    [[nodiscard]] friend bool operator==(const GlyphKey&, const GlyphKey&) noexcept = default;
  };
  struct GlyphKeyHash
  {
    [[nodiscard]] std::size_t operator()(const GlyphKey& _key) const noexcept;
  };

  /// A glyph as it sits in the atlas, and where its top left is from the pen on the baseline.
  struct AtlasGlyph
  {
    AtlasSlot slot;
    std::int32_t left = 0;
    std::int32_t top = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool placed = false; // false for a glyph with no pixels (a space), or one that did not fit
  };

  [[nodiscard]] IDWriteTextFormat* Format(const TextStyle& _style);
  [[nodiscard]] IDWriteTextLayout* Layout(std::wstring_view _text, const TextStyle& _style, float _maxWidthPixels);
  [[nodiscard]] const AtlasGlyph& Rasterize(const GlyphKey& _key, const DWRITE_GLYPH_RUN& _run, float _subpixelOffset);
  [[nodiscard]] bool BuildOnce(std::span<const TextItem> _items, std::vector<GlyphInstance>& _outGlyphs,
                               std::vector<std::size_t>& _outFirstGlyph);
  void ClearAtlas();

  Microsoft::WRL::ComPtr<IDWriteFactory2> m_factory;
  std::unordered_map<std::uint32_t, Microsoft::WRL::ComPtr<IDWriteTextFormat>> m_formats;
  std::unordered_map<LayoutKey, Microsoft::WRL::ComPtr<IDWriteTextLayout>, LayoutKeyHash> m_layouts;
  std::unordered_map<LayoutKey, Microsoft::WRL::ComPtr<IDWriteTextLayout>, LayoutKeyHash> m_previousLayouts;

  // The faces glyphs were cached from are held, so that a face's address cannot be reused by
  // another while a glyph is cached under it.
  std::unordered_map<IDWriteFontFace*, Microsoft::WRL::ComPtr<IDWriteFontFace>> m_faces;
  std::unordered_map<GlyphKey, AtlasGlyph, GlyphKeyHash> m_glyphs;
  AtlasPacker m_packer;
  std::vector<GlyphUpload> m_uploads;
  std::vector<std::uint8_t> m_pendingPixels;
  std::vector<std::uint8_t> m_scratch;

  // The run being collected.
  std::vector<GlyphInstance>* m_collecting = nullptr;
  bool m_atlasFull = false;
};

} // namespace NeuronClient
