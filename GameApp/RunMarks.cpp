#include "pch.h"

#include "RunMarks.h"

#include "SaveArchive.h"

namespace GameApp
{

void RunMarks::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(counting);
  _archive.Value(delayScaleHundredths);
  if (_archive.IsReading() && delayScaleHundredths < 0)
  {
    _archive.Fail();
  }
}

} // namespace GameApp
