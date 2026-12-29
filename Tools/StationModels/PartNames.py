"""Every part of the station and the ships, with the number it has for good, and what StationParts.h says of it.

A part's number is its value in enum class StationPart, edited by hand in NeuronClient/StationParts.h, and its file is
GameData/Models/<name>.glb (ADR-077). Check.py holds the header equal to this table. A new part takes the next free
number and a file of its name; a number is never given to another part, so the game's code and the files cannot come to
disagree about what a number means.

This module imports nothing, so that Check.py can read it without Blender.
"""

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
  'ShieldField': 17,
  'ShieldCoil': 18,
  'SeatShip': 19,
  'SurveyShip': 20,
  'GuardShip': 21,
  'Freighter': 22,
  'Settler': 23,
  'Trader': 24,
  'Raider': 25,
  'Exhaust': 26,
  'Plume': 27,
  'MineHead': 28,
  'MineBin': 29,
  'IceStill': 30,
  'IceTank': 31,
  'LifterFoot': 32,
}

# What the header says of each part, beside its name, and the first line of its file.
PART_NOTES = {
  'Keel': "the lifter's berth, the reactor and its radiators: the foot of every station",
  'DepotTier': 'a length of spine with two cradles: one for every two levels of the Depot',
  'DepotTank': 'one tank, at +X of its tier: one a level',
  'ShipyardEnd': "the spider at each end of the Shipyard's frame",
  'ShipyardBay': 'one bay of the frame a hull is built in: one a level',
  'HabitatRing': 'one ring: one a level',
  'DockHub': "one length of the Dock's hub, the socket of one arm: one a level",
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
  'ShieldField': "the Shield's glow, a capsule all of glow, made for a station 600 m tall",
  'ShieldCoil': 'one coil of the field, round the spire, with no lamp: one a level',
  'SeatShip': "the seat's own ship, 30 m",
  'SurveyShip': 'the survey ship, 45 m',
  'GuardShip': 'the guard ship, 60 m',
  'Freighter': 'the freighter, 110 m',
  'Settler': 'the settler, 120 m',
  'Trader': "the trader's ship, 80 m",
  'Raider': 'a raider, 50 m',
  'Exhaust': "the seat's ship's engine's core, all of glow: its hot face, seen through the throat (C-36)",
  'Plume': 'the room its plume is drawn in while it burns, all of glow (C-46)',
  'MineHead': 'the Mine on the ground: its head, with the headframe over the shaft',
  'MineBin': 'one bin of the Mine, on a ring round its head: one a level',
  'IceStill': 'the Ice works on the ground: its still',
  'IceTank': 'one tank of the Ice works, on a ring round its still: one a level',
  'LifterFoot': "the pad and the mast the lifter's cable comes down to",
}

# The named points the game places ships by (ADR-077): the empty nodes each part's file must hold. StationParts.h's
# STATION_REQUIRED_NODES says the same, and Check.py holds the two equal.
REQUIRED_NODES = {
  'Keel': ['Top'],
  'DepotTier': ['Top', 'Tank1', 'Tank2'],
  'ShipyardEnd': ['Top'],
  'ShipyardBay': ['Top'],
  'HabitatRing': ['Top'],
  'DockHub': ['Top', 'Arm'],
  'DockArm': ['Berth'],
  'CommandCore': ['Top', 'Lock'],
  'CommandDeck': ['Top'],
  'CommandCap': ['Top'],
  'LabCore': ['Top', 'Boom1', 'Boom2', 'Boom3'],
  'ArrayMast': ['Top'],
  'ArrayTip': ['Top'],
  'Collar': ['Top'],
  'BuildFrame': ['Top'],
}

# The points that stand on the spire's axis, of which the game reads only the height and the turn (D318): every Top, and
# the sockets a part carries another part on.
ON_AXIS_NODES = ('Top', 'Arm', 'Tank1', 'Tank2', 'Boom1', 'Boom2', 'Boom3')
