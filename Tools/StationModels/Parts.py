"""Every part of the baked table, with the number it has there for good.

A part's number is its value in enum class StationPart and its partId in StationParts.bin. A new part takes
the next free number; a number is never given to another part, so the game's code and an old table cannot
come to disagree about what a number means.
"""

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

FAMILIES = (Keel, Depot, Shipyard, Habitat, Dock, Command, Lab, Array, Frames, Shield, Hulls)

PART_IDS = {
  'Keel': 0,
  'DepotTier': 1,
  'DepotTank': 2,
  'ShipyardEnd': 3,
  'ShipyardBay': 4,
  'HabitatRing': 5,
  'DockHub': 6,
  'DockArm': 7,
  'CommandCore': 8,
  'CommandDeck': 9,
  'CommandCap': 10,
  'LabCore': 11,
  'LabBoom': 12,
  'ArrayMast': 13,
  'ArrayTip': 14,
  'Collar': 15,
  'BuildFrame': 16,
  'ShieldFrame': 17,
  'ShieldHoop': 18,
  'SeatShip': 19,
  'SurveyShip': 20,
  'GuardShip': 21,
  'Freighter': 22,
  'Settler': 23,
  'Trader': 24,
  'Raider': 25,
}

# What the generated header says of each part, beside its name.
PART_NOTES = {
  'Keel': "the lifter's berth, the reactor and its radiators: the foot of every station",
  'DepotTier': 'a length of spine with two cradles: one for every two levels of the Depot',
  'DepotTank': 'one tank, at +X of its tier: one a level',
  'ShipyardEnd': "the spider at each end of the Shipyard's frame",
  'ShipyardBay': 'one bay of the frame a hull is built in: one a level',
  'HabitatRing': 'one ring: one a level',
  'DockHub': 'the drum the arms stand out from',
  'DockArm': 'one arm, along +X: one a level',
  'CommandCore': 'Command at level 1, with the lock toward +Z',
  'CommandDeck': 'one deck on the core: one for each level above 1',
  'CommandCap': 'the roof over the topmost deck',
  'LabCore': 'the drum the booms pass through',
  'LabBoom': 'one instrument boom, along X: one a level',
  'ArrayMast': 'a length of mast with a dish: one a level',
  'ArrayTip': "the mast's head, with its fine antennae",
  'Collar': 'the empty place of a free site',
  'BuildFrame': 'the scaffold round a section in build, stretched along the spire to fit',
  'ShieldFrame': "the Shield's ribs, made for a station 600 m tall",
  'ShieldHoop': 'one hoop of emitters: one a level',
  'SeatShip': "the seat's own ship, 30 m",
  'SurveyShip': 'the survey ship, 45 m',
  'GuardShip': 'the guard ship, 60 m',
  'Freighter': 'the freighter, 110 m',
  'Settler': 'the settler, 120 m',
  'Trader': "the trader's ship, 80 m",
  'Raider': 'a raider, 50 m',
}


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
