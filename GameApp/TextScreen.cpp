#include "pch.h"

#include "TextScreen.h"

#include <array>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

// Placeholder prose for measuring text, written for the workbench; none of it is the game's.
constexpr std::array<std::wstring_view, 9> PARAGRAPHS = {
  L"The desk keeps its own hours. A report written at Vesper an hour ago arrives as if it were news, and by the time an answer "
  L"could reach the people who wrote it, the thing they wrote about has already happened one way or the other.",
  L"So the reports are read for what they leave unsaid as much as for what they say: the age of every figure, the margin "
  L"of every estimate, and the quiet that follows a convoy which should by now have called in from the Cut.",
  L"Orders are written to be carried out by people who will not be able to ask what was meant. Each names its aim, its "
  L"end, what is to be done if the aim cannot be met, and what reports to expect, so that their absence says something too.",
  L"A region's doctrine is the standing answer to the questions it cannot afford to send home. It says what odds may be "
  L"accepted, what may be spent to hold a settlement, and when a commander should stop waiting and act.",
  L"Light takes five hours to cross from Home to the Pale. A ship at a third of a gravity takes a month. Between the two "
  L"lies everything the desk can know and nothing it can change in time, unless it changed it long before.",
  L"The figures in a ledger are honest about their age. A pool of propellant counted yesterday at Ashfall is shown as "
  L"yesterday's count, with what it has probably become since, and the two are never quietly merged into one.",
  L"Most days nothing happens that needs a decision, and the game says so rather than inventing one. The desk is a "
  L"place to come back to, not a place to stay; it should be read in a few minutes and left with confidence.",
  L"When something does need a decision it arrives with what it would cost to make it now, what it would cost to wait "
  L"for the next report, and which of the people out there will have acted on their own by the time the answer lands.",
  L"Text here is set in Segoe UI by DirectWrite, laid out and wrapped at the width of its column, then drawn as glyph "
  L"quads from an atlas: each glyph is rasterised once at a quarter-pixel position and reused for every frame after.",
};

} // namespace

void TextScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const FrameStats& _stats)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();

  const std::wstring gpu =
    _stats.gpuMilliseconds.has_value() ? std::format(L"{:.2f} ms", *_stats.gpuMilliseconds) : std::wstring(L"not measured");
  const std::wstring summary =
    std::format(L"{} glyphs on screen · CPU {:.2f} ms · GPU {} (the previous frame)", _stats.glyphs, _stats.cpuMilliseconds, gpu);
  float top = _area.top;
  top += _ui.Label({_area.left, top, _area.right, _area.bottom}, summary, _ui.Body(), theme.accent) + spacing;

  const std::size_t panes = NeuronClient::PaneCount(_ui.Class());
  const std::vector<NeuronClient::Rect> columns =
    NeuronClient::Columns({_area.left, top, _area.right, _area.bottom}, panes, spacing * 2.0f);
  std::vector<float> columnTops(columns.size());
  for (std::size_t index = 0; index < columns.size(); ++index)
  {
    columnTops[index] = columns[index].top;
  }

  // Paragraphs go to whichever column is shortest, so the columns end near one another.
  for (std::size_t index = 0; index < PARAGRAPHS.size() * 2; ++index)
  {
    std::size_t column = 0;
    for (std::size_t candidate = 1; candidate < columns.size(); ++candidate)
    {
      if (columnTops[candidate] < columnTops[column])
      {
        column = candidate;
      }
    }
    const NeuronClient::Rect& pane = columns[column];
    if (columnTops[column] >= pane.bottom)
    {
      break;
    }
    const bool heading = index % 3 == 0;
    if (heading)
    {
      columnTops[column] += _ui.Label({pane.left, columnTops[column], pane.right, pane.bottom}, std::format(L"Dispatch {}", index / 3 + 1),
                                      _ui.Heading(), theme.text);
    }
    columnTops[column] += _ui.Label({pane.left, columnTops[column], pane.right, pane.bottom}, PARAGRAPHS[index % PARAGRAPHS.size()],
                                    _ui.Body(), index % 2 == 0 ? theme.text : theme.mutedText) +
                          spacing;
  }
}

} // namespace GameApp
