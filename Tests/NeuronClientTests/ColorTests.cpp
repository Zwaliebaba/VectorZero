#include "pch.h"

#include "Color.h"
#include "Ui.h"

#include <array>
#include <cmath>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::DisplayFromLinear;
using NeuronClient::LinearFromDisplay;

namespace NeuronClientTests
{

// The sRGB transfer the 3D passes light through (C-25, ADR-072): the game decodes what it authored as the screen shows
// it, and the back buffer's sRGB view encodes the light the passes give. These are IEC 61966-2-1's, which the view
// applies, and the shaders' LinearFromDisplay is the same arithmetic.
TEST_CLASS(ColorTests)
{
public:
  TEST_METHOD(TheTransferIsTheStandardsAtItsKnownPoints)
  {
    Assert::AreEqual(0.0f, LinearFromDisplay(0.0f));
    Assert::AreEqual(1.0f, LinearFromDisplay(1.0f), 1e-6f);
    Assert::AreEqual(0.214041f, LinearFromDisplay(0.5f), 1e-5f, L"Half the screen's level is a fifth of the light");
    // The two pieces meet where the standard joins them.
    Assert::AreEqual(0.0031308f, LinearFromDisplay(0.04045f), 1e-6f);
    Assert::AreEqual(0.04045f, DisplayFromLinear(0.0031308f), 1e-5f);
    Assert::AreEqual(0.5f, DisplayFromLinear(0.214041f), 1e-5f);
  }

  TEST_METHOD(EveryLevelOfTheScreenComesBackAsItWas)
  {
    // A face lit full gives the light of its authored colour, and the view writes that colour back: every one of the
    // 256 levels of an 8-bit channel round-trips.
    for (int level = 0; level <= 255; ++level)
    {
      const float display = static_cast<float>(level) / 255.0f;
      const int back = static_cast<int>(std::lround(DisplayFromLinear(LinearFromDisplay(display)) * 255.0f));
      Assert::AreEqual(level, back);
    }
  }

  TEST_METHOD(ALittleLightReadsAsMoreThanALittleOfTheScreen)
  {
    // What the passes gained: 6% of the star's light on a white wall is written at 27% of the screen's range, where
    // before it was written at 6% and read as black.
    Assert::AreEqual(0.27f, DisplayFromLinear(0.06f), 0.005f);
    // The interface's colours are display values and are never decoded: the theme's background is what it says.
    const NeuronClient::Color decoded = LinearFromDisplay(NeuronClient::DEFAULT_THEME.background);
    Assert::AreEqual(NeuronClient::DEFAULT_THEME.background.alpha, decoded.alpha, L"Alpha is a coverage, kept");
    Assert::AreEqual(NeuronClient::DEFAULT_THEME.background.red, DisplayFromLinear(decoded.red), 1e-5f);
  }
};

} // namespace NeuronClientTests
