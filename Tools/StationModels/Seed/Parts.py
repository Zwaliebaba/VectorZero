"""The scripts that build the parts PartNames.py numbers, gathered in the order of those numbers."""

import Array
import Command
import Depot
import Dock
import Frames
import Habitat
import Hulls
import Keel
import Lab
import Shield
import Shipyard
from PartNames import PART_IDS

FAMILIES = (Keel, Depot, Shipyard, Habitat, Dock, Command, Lab, Array, Frames, Shield, Hulls)

def Builders():
  """The parts in the order of their numbers: (name, number, the function that builds it)."""
  found = {}
  for family in FAMILIES:
    for name, build in family.PARTS.items():
      if name in found:
        raise ValueError(f'{name} is built by two scripts')
      found[name] = build
  if set(found) != set(PART_IDS):
    raise ValueError(f'the scripts and PART_IDS disagree: {sorted(set(found) ^ set(PART_IDS))}')
  if sorted(PART_IDS.values()) != list(range(len(PART_IDS))):
    raise ValueError('the part numbers are not 0 to count - 1, each once')
  return [(name, number, found[name]) for name, number in sorted(PART_IDS.items(), key=lambda item: item[1])]
