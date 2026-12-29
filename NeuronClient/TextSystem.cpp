#include "pch.h"

#include "TextSystem.h"

#include "PixMarkers.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <functional>
#include <new>
#include <utility>

#pragma comment(lib, "dwrite.lib")

namespace NeuronClient
{

namespace
{

constexpr const wchar_t* FONT_FAMILY = L"Segoe UI";
constexpr const wchar_t* LOCALE = L"en-us";
constexpr float UNBOUNDED_HEIGHT_PIXELS = 1.0e6f;

[[nodiscard]] std::size_t Mix(std::size_t _seed, std::size_t _value) noexcept
{
  return _seed ^ (_value + 0x9E3779B97F4A7C15ULL + (_seed << 6) + (_seed >> 2));
}

[[nodiscard]] std::array<float, 4> Premultiplied(const Color& _color) noexcept
{
  return {_color.red * _color.alpha, _color.green * _color.alpha, _color.blue * _color.alpha, _color.alpha};
}

/// DirectWrite's side of the text: it calls DrawGlyphRun for each run of glyphs of one font, with
/// its pen on the baseline. Everything goes to the TextSystem. It lives on the stack for one Draw,
/// so it counts no references.
class GlyphRunCollector final : public IDWriteTextRenderer
{
public:
  GlyphRunCollector(TextSystem& _text, const std::array<float, 4>& _color) noexcept
    : m_text(_text),
      m_color(_color)
  {
  }

  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID _interfaceId, void** _object) noexcept override
  {
    if (_object == nullptr)
    {
      return E_POINTER;
    }
    if (_interfaceId == __uuidof(IUnknown) || _interfaceId == __uuidof(IDWritePixelSnapping) ||
        _interfaceId == __uuidof(IDWriteTextRenderer))
    {
      *_object = static_cast<IDWriteTextRenderer*>(this);
      return S_OK;
    }
    *_object = nullptr;
    return E_NOINTERFACE;
  }
  ULONG STDMETHODCALLTYPE AddRef() noexcept override
  {
    return 1;
  }
  ULONG STDMETHODCALLTYPE Release() noexcept override
  {
    return 1;
  }

  HRESULT STDMETHODCALLTYPE IsPixelSnappingDisabled(void* /*_context*/, BOOL* _isDisabled) noexcept override
  {
    // Snapping on: DirectWrite puts each line's baseline on a whole pixel.
    *_isDisabled = FALSE;
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetCurrentTransform(void* /*_context*/, DWRITE_MATRIX* _transform) noexcept override
  {
    *_transform = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetPixelsPerDip(void* /*_context*/, FLOAT* _pixelsPerDip) noexcept override
  {
    *_pixelsPerDip = 1.0f;
    return S_OK;
  }

  HRESULT STDMETHODCALLTYPE DrawGlyphRun(void* /*_context*/, FLOAT _baselineX, FLOAT _baselineY, DWRITE_MEASURING_MODE /*_measuringMode*/,
                                         const DWRITE_GLYPH_RUN* _run, const DWRITE_GLYPH_RUN_DESCRIPTION* /*_description*/,
                                         IUnknown* /*_effect*/) noexcept override
  {
    if (_run == nullptr)
    {
      return E_INVALIDARG;
    }
    try
    {
      m_text.AddGlyphRun(_baselineX, _baselineY, *_run, m_color);
    }
    catch (const std::bad_alloc&)
    {
      return E_OUTOFMEMORY;
    }
    catch (...)
    {
      return E_FAIL;
    }
    return S_OK;
  }

  // The interface kit draws no underlines, strikethroughs or inline objects.
  HRESULT STDMETHODCALLTYPE DrawUnderline(void* /*_context*/, FLOAT /*_baselineX*/, FLOAT /*_baselineY*/,
                                          const DWRITE_UNDERLINE* /*_underline*/, IUnknown* /*_effect*/) noexcept override
  {
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE DrawStrikethrough(void* /*_context*/, FLOAT /*_baselineX*/, FLOAT /*_baselineY*/,
                                              const DWRITE_STRIKETHROUGH* /*_strikethrough*/, IUnknown* /*_effect*/) noexcept override
  {
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE DrawInlineObject(void* /*_context*/, FLOAT /*_originX*/, FLOAT /*_originY*/, IDWriteInlineObject* /*_object*/,
                                             BOOL /*_isSideways*/, BOOL /*_isRightToLeft*/, IUnknown* /*_effect*/) noexcept override
  {
    return S_OK;
  }

private:
  TextSystem& m_text;
  std::array<float, 4> m_color;
};

} // namespace

std::size_t TextSystem::LayoutKeyHash::operator()(const LayoutKey& _key) const noexcept
{
  std::size_t hash = std::hash<std::wstring>{}(_key.text);
  hash = Mix(hash, std::bit_cast<std::uint32_t>(_key.style.emPixels));
  hash = Mix(hash, static_cast<std::size_t>(_key.style.weight) * 4 + static_cast<std::size_t>(_key.style.align));
  hash = Mix(hash, _key.style.singleLine ? 1u : 0u);
  hash = Mix(hash, std::bit_cast<std::uint32_t>(_key.style.trackingEms));
  return Mix(hash, static_cast<std::size_t>(static_cast<std::uint32_t>(_key.widthQuarterPixels)));
}

std::size_t TextSystem::GlyphKeyHash::operator()(const GlyphKey& _key) const noexcept
{
  std::size_t hash = std::hash<const void*>{}(_key.face);
  hash = Mix(hash, _key.index);
  hash = Mix(hash, static_cast<std::size_t>(_key.subpixel) * 2 + (_key.sideways ? 1 : 0));
  return Mix(hash, static_cast<std::size_t>(static_cast<std::uint32_t>(_key.emSixtyFourths)));
}

TextSystem::TextSystem()
  : m_packer(ATLAS_TEXELS, ATLAS_TEXELS, ATLAS_GAP_TEXELS)
{
}

TextSystem::~TextSystem() noexcept = default;

bool TextSystem::Create() noexcept
{
  // IDWriteFactory2 (Windows 8.1) is the first that can rasterise to grayscale coverage.
  return SUCCEEDED(
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory2), reinterpret_cast<IUnknown**>(m_factory.GetAddressOf())));
}

void TextSystem::NextFrame()
{
  m_previousLayouts.swap(m_layouts);
  m_layouts.clear();
}

Size TextSystem::Measure(std::wstring_view _text, const TextStyle& _style, float _maxWidthPixels)
{
  IDWriteTextLayout* layout = Layout(_text, _style, _maxWidthPixels);
  DWRITE_TEXT_METRICS metrics = {};
  if (layout == nullptr || FAILED(layout->GetMetrics(&metrics)))
  {
    return {0.0f, _style.emPixels * 1.2f};
  }
  return {metrics.width, metrics.height};
}

void TextSystem::Build(std::span<const TextItem> _items, std::vector<GlyphInstance>& _outGlyphs, std::vector<std::size_t>& _outFirstGlyph)
{
  const CpuScope event("TextSystem.Build");
  m_uploads.clear();
  m_pendingPixels.clear();
  if (!BuildOnce(_items, _outGlyphs, _outFirstGlyph))
  {
    // The atlas filled up. Start it again from what this frame shows; whatever still does not fit
    // is left out of this frame rather than drawn from a stale slot.
    ClearAtlas();
    static_cast<void>(BuildOnce(_items, _outGlyphs, _outFirstGlyph));
  }
}

bool TextSystem::BuildOnce(std::span<const TextItem> _items, std::vector<GlyphInstance>& _outGlyphs,
                           std::vector<std::size_t>& _outFirstGlyph)
{
  _outGlyphs.clear();
  _outFirstGlyph.clear();
  m_atlasFull = false;
  m_collecting = &_outGlyphs;

  for (const TextItem& item : _items)
  {
    _outFirstGlyph.push_back(_outGlyphs.size());
    IDWriteTextLayout* layout = Layout(item.text, item.style, item.bounds.Width());
    if (layout == nullptr)
    {
      continue;
    }
    GlyphRunCollector collector(*this, Premultiplied(item.color));
    layout->Draw(nullptr, &collector, item.bounds.left, item.bounds.top);
  }
  _outFirstGlyph.push_back(_outGlyphs.size());

  m_collecting = nullptr;
  return !m_atlasFull;
}

void TextSystem::AddGlyphRun(float _baselineX, float _baselineY, const DWRITE_GLYPH_RUN& _run, const std::array<float, 4>& _color)
{
  if (m_collecting == nullptr || _run.fontFace == nullptr)
  {
    return;
  }
  m_faces.try_emplace(_run.fontFace, _run.fontFace);

  const bool rightToLeft = (_run.bidiLevel & 1u) != 0;
  const auto emSixtyFourths = static_cast<std::int32_t>(std::lround(_run.fontEmSize * 64.0f));
  float pen = _baselineX;
  for (UINT32 index = 0; index < _run.glyphCount; ++index)
  {
    const float advance = _run.glyphAdvances != nullptr ? _run.glyphAdvances[index] : 0.0f;
    float x = rightToLeft ? pen - advance : pen;
    float y = _baselineY;
    if (_run.glyphOffsets != nullptr)
    {
      x += rightToLeft ? -_run.glyphOffsets[index].advanceOffset : _run.glyphOffsets[index].advanceOffset;
      y -= _run.glyphOffsets[index].ascenderOffset;
    }
    pen += rightToLeft ? -advance : advance;

    // The glyph goes on a whole pixel, rasterised at the quarter pixel nearest below its pen.
    const float wholeX = std::floor(x);
    const auto step =
      std::min<std::uint32_t>(SUBPIXEL_STEPS - 1, static_cast<std::uint32_t>((x - wholeX) * static_cast<float>(SUBPIXEL_STEPS)));
    const GlyphKey key = {_run.fontFace, _run.glyphIndices[index], static_cast<std::uint8_t>(step), emSixtyFourths,
                          _run.isSideways != FALSE};
    const AtlasGlyph& glyph = Rasterize(key, _run, static_cast<float>(step) / static_cast<float>(SUBPIXEL_STEPS));
    if (!glyph.placed)
    {
      continue;
    }

    GlyphInstance instance;
    instance.x = wholeX + static_cast<float>(glyph.left);
    instance.y = std::round(y) + static_cast<float>(glyph.top);
    instance.width = static_cast<float>(glyph.width);
    instance.height = static_cast<float>(glyph.height);
    instance.atlasX = static_cast<float>(glyph.slot.x);
    instance.atlasY = static_cast<float>(glyph.slot.y);
    instance.color = _color;
    m_collecting->push_back(instance);
  }
}

const TextSystem::AtlasGlyph& TextSystem::Rasterize(const GlyphKey& _key, const DWRITE_GLYPH_RUN& _run, float _subpixelOffset)
{
  static constexpr AtlasGlyph NOT_PLACED = {};
  if (const auto found = m_glyphs.find(_key); found != m_glyphs.end())
  {
    return found->second;
  }

  const UINT16 glyphIndex = _key.index;
  const FLOAT noAdvance = 0.0f;
  DWRITE_GLYPH_RUN single = {};
  single.fontFace = _run.fontFace;
  single.fontEmSize = _run.fontEmSize;
  single.glyphCount = 1;
  single.glyphIndices = &glyphIndex;
  single.glyphAdvances = &noAdvance;
  single.isSideways = _run.isSideways;

  Microsoft::WRL::ComPtr<IDWriteGlyphRunAnalysis> analysis;
  RECT bounds = {};
  if (FAILED(m_factory->CreateGlyphRunAnalysis(&single, nullptr, DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, DWRITE_MEASURING_MODE_NATURAL,
                                               DWRITE_GRID_FIT_MODE_DEFAULT, DWRITE_TEXT_ANTIALIAS_MODE_GRAYSCALE, _subpixelOffset, 0.0f,
                                               &analysis)) ||
      FAILED(analysis->GetAlphaTextureBounds(DWRITE_TEXTURE_ALIASED_1x1, &bounds)) || bounds.right <= bounds.left ||
      bounds.bottom <= bounds.top)
  {
    // A space, or a glyph DirectWrite could not rasterise: remembered as nothing to draw.
    return m_glyphs.emplace(_key, NOT_PLACED).first->second;
  }

  const auto width = static_cast<std::uint32_t>(bounds.right - bounds.left);
  const auto height = static_cast<std::uint32_t>(bounds.bottom - bounds.top);
  const std::size_t texels = static_cast<std::size_t>(width) * height;

  // A grayscale analysis gives its coverage only through the texture named for aliased text:
  // DWRITE_TEXTURE_ALIASED_1x1, one byte a texel, which here holds antialiased coverage (ADR-007).
  // It has no CLEARTYPE_3x1 texture; asked for one, it has nothing to draw.
  const std::size_t pendingBytes = m_pendingPixels.size();
  m_pendingPixels.resize(pendingBytes + texels);
  if (FAILED(analysis->CreateAlphaTexture(DWRITE_TEXTURE_ALIASED_1x1, &bounds, m_pendingPixels.data() + pendingBytes,
                                          static_cast<UINT32>(texels))))
  {
    m_pendingPixels.resize(pendingBytes);
    return m_glyphs.emplace(_key, NOT_PLACED).first->second;
  }

  const std::optional<AtlasSlot> slot = m_packer.Place(width, height);
  if (!slot.has_value())
  {
    // Not remembered: once the atlas has been cleared, this glyph is tried again.
    m_pendingPixels.resize(pendingBytes);
    m_atlasFull = true;
    return NOT_PLACED;
  }

  GlyphUpload upload;
  upload.slot = *slot;
  upload.width = width;
  upload.height = height;
  upload.firstByte = pendingBytes;
  m_uploads.push_back(upload);

  AtlasGlyph glyph;
  glyph.slot = *slot;
  glyph.left = bounds.left;
  glyph.top = bounds.top;
  glyph.width = width;
  glyph.height = height;
  glyph.placed = true;
  return m_glyphs.emplace(_key, glyph).first->second;
}

void TextSystem::ClearAtlas()
{
  m_packer.Clear();
  m_glyphs.clear();
  m_uploads.clear();
  m_pendingPixels.clear();
}

IDWriteTextFormat* TextSystem::Format(const TextStyle& _style)
{
  const auto emSixtyFourths = static_cast<std::uint32_t>(std::lround(std::max(1.0f, _style.emPixels) * 64.0f));
  const std::uint32_t key = (emSixtyFourths << 5u) | (static_cast<std::uint32_t>(_style.weight) << 3u) |
                            (static_cast<std::uint32_t>(_style.align) << 1u) | (_style.singleLine ? 1u : 0u);
  if (const auto found = m_formats.find(key); found != m_formats.end())
  {
    return found->second.Get();
  }

  Microsoft::WRL::ComPtr<IDWriteTextFormat> format;
  const DWRITE_FONT_WEIGHT weight = _style.weight == FontWeight::Bold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_REGULAR;
  if (FAILED(m_factory->CreateTextFormat(FONT_FAMILY, nullptr, weight, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                         static_cast<float>(emSixtyFourths) / 64.0f, LOCALE, &format)))
  {
    return nullptr;
  }
  switch (_style.align)
  {
  case TextAlign::Leading:
    format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    break;
  case TextAlign::Center:
    format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    break;
  case TextAlign::Trailing:
    format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
    break;
  }
  format->SetWordWrapping(_style.singleLine ? DWRITE_WORD_WRAPPING_NO_WRAP : DWRITE_WORD_WRAPPING_WRAP);
  return m_formats.emplace(key, std::move(format)).first->second.Get();
}

IDWriteTextLayout* TextSystem::Layout(std::wstring_view _text, const TextStyle& _style, float _maxWidthPixels)
{
  // The kit uses very large widths for unwrapped measurement. Clamp before multiplying and
  // round up so a measured label never loses its final letter to quarter-pixel quantization.
  constexpr float MAXIMUM_LAYOUT_WIDTH_PIXELS = 1.0e6f;
  const float bounded =
    std::isfinite(_maxWidthPixels) ? std::clamp(_maxWidthPixels, 1.0f, MAXIMUM_LAYOUT_WIDTH_PIXELS) : MAXIMUM_LAYOUT_WIDTH_PIXELS;
  LayoutKey key = {std::wstring(_text), _style, static_cast<std::int32_t>(std::ceil(bounded * 4.0f))};
  if (const auto found = m_layouts.find(key); found != m_layouts.end())
  {
    return found->second.Get();
  }
  if (auto previous = m_previousLayouts.find(key); previous != m_previousLayouts.end())
  {
    Microsoft::WRL::ComPtr<IDWriteTextLayout> layout = std::move(previous->second);
    m_previousLayouts.erase(previous);
    return m_layouts.emplace(std::move(key), std::move(layout)).first->second.Get();
  }

  // Marked only on a miss: a new DirectWrite layout is the cost; a cached one is a lookup.
  const CpuScope event("TextSystem.CreateLayout");
  IDWriteTextFormat* format = Format(_style);
  if (format == nullptr)
  {
    return nullptr;
  }
  Microsoft::WRL::ComPtr<IDWriteTextLayout> layout;
  const float width = static_cast<float>(key.widthQuarterPixels) / 4.0f;
  if (FAILED(m_factory->CreateTextLayout(key.text.data(), static_cast<UINT32>(key.text.size()), format, width, UNBOUNDED_HEIGHT_PIXELS,
                                         &layout)))
  {
    return nullptr;
  }
  if (_style.trackingEms != 0.0f)
  {
    // IDWriteTextLayout1 comes with the factory's own version. Without it the text is set without the extra room.
    Microsoft::WRL::ComPtr<IDWriteTextLayout1> spaced;
    if (SUCCEEDED(layout.As(&spaced)))
    {
      static_cast<void>(spaced->SetCharacterSpacing(0.0f, _style.trackingEms * _style.emPixels, 0.0f,
                                                    DWRITE_TEXT_RANGE{0, static_cast<UINT32>(key.text.size())}));
    }
  }
  return m_layouts.emplace(std::move(key), std::move(layout)).first->second.Get();
}

} // namespace NeuronClient
