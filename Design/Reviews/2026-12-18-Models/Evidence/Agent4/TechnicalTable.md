# Agent 4: per-model technical table

Made by `TechnicalTable.py` from the tables it names; nothing here is typed by hand. Pixels per metre are the largest found on a rendered Software-preview frame (`PixelsPerMeter.py`): play on the desktop size, arrival on the tablet size. A triangle is "under one pixel" when its whole area, seen face on at that scale, is less than one pixel. Facet error and bevel width in pixels are the length in metres times the part's largest pixels per metre in that frame, so at the arrival they are an upper bound for a form that is not the nearest thing in the frame; the report gives the figure at the form itself where it cites one. BuildFrame is drawn stretched up its height (2.4 times in t-building), and its pixels per metre here are per metre of the file, not of the world.

## Cost and topology

| part | vertices | triangles | lights | shells | openEdges | nonManifoldEdges | slivers | buriedTriangleShare | buriedAreaShare | coincidentExposedSquareMeters | nearOverlaySquareMeters | nearSmallestGapMillimeters |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Keel | 3797 | 4836 | 6 | 96 | 84 | 0 | 144 | 0.388 | 0.251 | 0.0 | 0.0 |  |
| DepotTier | 992 | 1324 | 0 | 27 | 0 | 0 | 0 | 0.285 | 0.281 | 0.0 | 0.0 |  |
| DepotTank | 2918 | 3992 | 8 | 59 | 96 | 2 | 0 | 0.438 | 0.358 | 0.0 | 0.0 |  |
| ShipyardEnd | 1118 | 1488 | 0 | 31 | 0 | 8 | 0 | 0.22 | 0.248 | 0.0 | 0.0 |  |
| ShipyardBay | 2112 | 2732 | 8 | 68 | 0 | 16 | 100 | 0.294 | 0.336 | 0.0 | 0.0 |  |
| HabitatRing | 4646 | 6544 | 8 | 125 | 144 | 0 | 192 | 0.325 | 0.264 | 0.0 | 176.69 | 25.0 |
| DockHub | 1672 | 2300 | 0 | 49 | 0 | 0 | 0 | 0.517 | 0.505 | 0.0 | 0.0 |  |
| DockArm | 3112 | 4376 | 2 | 82 | 0 | 0 | 144 | 0.526 | 0.495 | 0.0 | 1.15 | 41.0 |
| CommandCore | 6424 | 8336 | 4 | 187 | 0 | 0 | 844 | 0.474 | 0.419 | 0.0 | 2498.55 | 15.0 |
| CommandDeck | 2448 | 3484 | 4 | 91 | 0 | 0 | 512 | 0.587 | 0.438 | 0.0 | 1233.99 | 15.0 |
| CommandCap | 1380 | 1876 | 0 | 41 | 0 | 0 | 108 | 0.413 | 0.313 | 0.0 | 0.0 |  |
| LabCore | 2672 | 3676 | 0 | 77 | 0 | 0 | 96 | 0.484 | 0.504 | 0.0 | 0.0 |  |
| LabBoom | 1316 | 1284 | 3 | 44 | 0 | 0 | 48 | 0.319 | 0.142 | 0.0 | 0.4 | 30.0 |
| ArrayMast | 3036 | 2576 | 4 | 56 | 24 | 14 | 0 | 0.292 | 0.142 | 0.0 | 0.0 |  |
| ArrayTip | 1498 | 1336 | 0 | 32 | 0 | 0 | 32 | 0.168 | 0.117 | 0.0 | 0.09 | 6.7 |
| Collar | 2886 | 3376 | 0 | 63 | 0 | 0 | 0 | 0.182 | 0.128 | 0.0 | 0.0 |  |
| BuildFrame | 2848 | 3136 | 0 | 65 | 0 | 8 | 128 | 0.214 | 0.122 | 0.0 | 0.0 |  |
| ShieldField | 4034 | 8064 | 0 | 1 | 0 | 0 | 0 | 0.0 | 0.0 | 0.0 | 0.0 |  |
| ShieldCoil | 2880 | 5184 | 0 | 50 | 0 | 0 | 0 | 0.139 | 0.135 | 0.0 | 0.0 |  |
| SeatShip | 2812 | 2628 | 4 | 53 | 0 | 0 | 40 | 0.372 | 0.366 | 0.0 | 4.78 | 21.9 |
| SurveyShip | 4200 | 4228 | 4 | 96 | 0 | 0 | 168 | 0.31 | 0.214 | 0.0 | 1.69 | 28.9 |
| GuardShip | 4976 | 5432 | 4 | 112 | 0 | 0 | 96 | 0.411 | 0.45 | 0.0 | 0.0 |  |
| Freighter | 9496 | 13528 | 4 | 328 | 0 | 0 | 924 | 0.385 | 0.213 | 4.91 | 0.46 | 21.7 |
| Settler | 10744 | 12868 | 8 | 192 | 0 | 0 | 288 | 0.361 | 0.352 | 8.66 | 0.0 |  |
| Trader | 7610 | 8472 | 6 | 166 | 0 | 0 | 120 | 0.439 | 0.385 | 0.0 | 2.31 | 35.0 |
| Raider | 3312 | 3460 | 8 | 67 | 0 | 0 | 104 | 0.329 | 0.215 | 0.0 | 0.0 |  |
| Exhaust | 33 | 32 | 0 | 1 | 32 | 0 | 0 | 0.0 | 0.0 | 0.0 | 0.0 |  |

## Closest views and where the triangles are

| part | playPxPerMeter | playFrame | arrivalPxPerMeter | arrivalFrame | trianglesUnderOnePixelAtPlay | trianglesUnderFourPixelsAtPlay | trianglesUnderOnePixelAtClosest |
|---|---|---|---|---|---|---|---|
| Keel | 10.5 | d-start | 15.18 | t-arrival-06-behind-095 | 0.01 | 0.126 | 0.003 |
| DepotTier | 4.09 | d-full-dock-close | 0.0 |  | 0.097 | 0.326 | 0.097 |
| DepotTank | 4.1 | d-full-dock-close | 0.0 |  | 0.261 | 0.449 | 0.261 |
| ShipyardEnd | 6.03 | d-dock-close | 0.0 |  | 0.022 | 0.151 | 0.022 |
| ShipyardBay | 6.03 | d-dock-close | 0.0 |  | 0.012 | 0.255 | 0.012 |
| HabitatRing | 4.35 | d-full-dock-close | 0.0 |  | 0.235 | 0.43 | 0.235 |
| DockHub | 5.97 | d-dock-close | 0.0 |  | 0.237 | 0.445 | 0.237 |
| DockArm | 6.1 | d-dock-close | 0.0 |  | 0.244 | 0.581 | 0.244 |
| CommandCore | 11.64 | d-start | 159.59 | t-arrival-08-upbell-109 | 0.072 | 0.17 | 0.0 |
| CommandDeck | 6.28 | d-dock-close | 0.0 |  | 0.227 | 0.335 | 0.227 |
| CommandCap | 11.15 | d-start | 68.14 | t-arrival-08-upbell-109 | 0.083 | 0.205 | 0.0 |
| LabCore | 6.19 | d-dock-close | 0.0 |  | 0.218 | 0.344 | 0.218 |
| LabBoom | 6.22 | d-dock-close | 0.0 |  | 0.137 | 0.287 | 0.137 |
| ArrayMast | 6.19 | d-dock-close | 0.0 |  | 0.149 | 0.329 | 0.149 |
| ArrayTip | 6.32 | d-dock-close | 0.0 |  | 0.24 | 0.512 | 0.24 |
| Collar | 10.55 | d-start | 18.89 | t-arrival-06-behind-095 | 0.0 | 0.071 | 0.0 |
| BuildFrame | 7.29 | d-dock-close | 0.0 |  | 0.031 | 0.163 | 0.031 |
| ShieldField | 2.78 | d-full-shield | 0.0 |  | 0.0 | 0.0 | 0.0 |
| ShieldCoil | 2.56 | d-full-shield | 0.0 |  | 0.111 | 0.296 | 0.111 |
| SeatShip | 6.18 | d-dock-close | 168.49 | t-arrival-05-bell-072 | 0.242 | 0.452 | 0.0 |
| SurveyShip | 5.76 | d-dock-close | 2.82 | t-arrival-03-wreck-031 | 0.096 | 0.278 | 0.096 |
| GuardShip | 6.48 | d-dock-close | 0.0 |  | 0.094 | 0.191 | 0.094 |
| Freighter | 4.78 | d-full-dock-close | 0.0 |  | 0.258 | 0.468 | 0.258 |
| Settler | 6.26 | d-dock-close | 0.0 |  | 0.042 | 0.156 | 0.042 |
| Trader | 6.7 | d-dock-close | 0.0 |  | 0.033 | 0.172 | 0.033 |
| Raider | 1.26 | t-siege | 0.0 |  | 0.74 | 0.9 | 0.74 |
| Exhaust | 0.0 |  | 148.18 | t-arrival-05-bell-075 |  |  | 0.0 |

## Edges and round forms

| part | bevelMinMeters | bevelMedianMeters | bevelMaxMeters | bevelMedianPixelsAtPlay | bevelMedianPixelsAtArrival | bevelledEdgeMeters | bare90EdgeMeters | roundForms | fewestSegments | worstRoundForm | worstSagittaMeters | facetErrorPixelsAtPlay | facetErrorPixelsAtArrival | hardPrisms |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Keel | 0.0948 | 0.2546 | 0.55 | 2.67 | 3.87 | 4181.7 | 2386.8 | 12 | 8 | accent N12 r7.39 | 0.252 | 2.64 | 3.82 |  |
| DepotTier | 0.2546 | 0.3111 | 0.5 | 1.27 |  | 682.6 | 335.6 | 7 | 8 | hull N12 r7.00 | 0.239 | 0.98 |  |  |
| DepotTank | 0.1061 | 0.1697 | 0.4 | 0.7 |  | 1215.0 | 1048.6 | 10 | 16 | panel N24 r7.78 | 0.067 | 0.27 |  |  |
| ShipyardEnd | 0.239 | 0.2687 | 0.4525 | 1.62 |  | 1164.9 | 1412.7 | 2 | 12 | panel N12 r7.25 | 0.247 | 1.49 |  |  |
| ShipyardBay | 0.1343 | 0.3253 | 0.4384 | 1.96 |  | 2362.3 | 3742.5 | 20 | 8 | panel N8 r0.94 | 0.072 | 0.43 |  |  |
| HabitatRing | 0.0806 | 0.2121 | 0.5233 | 0.92 |  | 4136.6 | 333.4 | 3 | 12 | hull N12 r7.00 | 0.239 | 1.04 |  |  |
| DockHub | 0.1273 | 0.1909 | 0.388 | 1.14 |  | 1741.0 | 87.0 | 0 |  |  |  |  |  | hull panel N12 r10.0 sagitta 0.34 m |
| DockArm | 0.058 | 0.181 | 0.536 | 1.1 |  | 2992.7 | 241.7 | 6 | 20 | truss N20 r2.37 | 0.029 | 0.18 |  |  |
| CommandCore | 0.0905 | 0.1697 | 0.5798 | 1.97 | 27.08 | 9338.6 | 3034.0 | 12 | 8 | truss N8 r1.21 | 0.092 | 1.08 | 14.74 |  |
| CommandDeck | 0.0948 | 0.226 | 0.5798 | 1.42 |  | 5830.6 | 1583.9 | 4 | 8 | truss N8 r1.21 | 0.092 | 0.58 |  |  |
| CommandCap | 0.0806 | 0.28 | 0.5857 | 3.12 | 19.08 | 2072.1 | 530.5 | 5 | 8 | hull panel truss N16 r7.44 | 0.143 | 1.59 | 9.74 |  |
| LabCore | 0.0849 | 0.1909 | 0.49 | 1.18 |  | 3329.1 | 87.0 | 0 |  |  |  |  |  | accent hull panel N12 r13.0 sagitta 0.44 m |
| LabBoom | 0.0849 | 0.2263 | 0.57 | 1.41 |  | 775.0 | 891.9 | 3 | 10 | panel N12 r4.62 | 0.157 | 0.98 |  |  |
| ArrayMast | 0.1556 | 0.297 | 0.4525 | 1.84 |  | 108.2 | 1929.2 | 9 | 12 | hull lamp N12 r4.15 | 0.141 | 0.88 |  |  |
| ArrayTip | 0.1245 | 0.1556 | 0.44 | 0.98 |  | 233.8 | 903.9 | 8 | 8 | truss N8 r1.21 | 0.092 | 0.58 |  |  |
| Collar | 0.1697 | 0.1697 | 0.48 | 1.79 | 3.21 | 944.9 | 1822.2 | 2 | 8 | hull N8 r7.00 | 0.533 | 5.62 | 10.06 |  |
| BuildFrame | 0.1697 | 0.5374 | 0.55 | 3.92 |  | 1760.4 | 4725.4 | 0 |  |  |  |  |  |  |
| ShieldField |  |  |  |  |  | 0.0 | 0.0 | 1 | 112 | glow N112 r140.00 | 0.055 | 0.15 |  |  |
| ShieldCoil | 0.2404 | 0.311 | 0.4525 | 0.8 |  | 6938.3 | 0.0 | 2 | 128 | panel N128 r125.31 | 0.038 | 0.1 |  |  |
| SeatShip | 0.0366 | 0.1128 | 0.5995 | 0.7 | 19.01 | 702.7 | 438.8 | 8 | 8 | hull panel N12 r1.34 | 0.046 | 0.28 | 7.67 |  |
| SurveyShip | 0.056 | 0.1714 | 0.4497 | 0.99 | 0.48 | 1266.5 | 1670.5 | 22 | 8 | accent N8 r0.90 | 0.068 | 0.39 | 0.19 |  |
| GuardShip | 0.0563 | 0.2529 | 0.5886 | 1.64 |  | 2324.9 | 1094.5 | 10 | 8 | truss N16 r3.56 | 0.068 | 0.44 |  |  |
| Freighter | 0.0609 | 0.2123 | 0.581 | 1.01 |  | 12305.7 | 2714.2 | 14 | 8 | panel truss N16 r2.90 | 0.056 | 0.27 |  |  |
| Settler | 0.0536 | 0.2946 | 0.5775 | 1.84 |  | 8026.9 | 4649.8 | 44 | 8 | accent hull panel N12 r4.39 | 0.15 | 0.94 |  |  |
| Trader | 0.0553 | 0.2679 | 0.5726 | 1.79 |  | 2516.1 | 4960.7 | 5 | 16 | hull N24 r10.43 | 0.089 | 0.6 |  |  |
| Raider | 0.056 | 0.1833 | 0.5884 | 0.23 |  | 1382.8 | 843.1 | 14 | 8 | accent lamp panel truss N12 r2.47 | 0.084 | 0.11 |  |  |
| Exhaust |  |  |  |  |  | 0.0 | 0.0 | 0 |  |  |  |  |  |  |

## UVs and textures

| part | texturedMaterials | texturedButUvDegenerate | decalAreaShare | decalTexelsPerMeter | texelsPerPixelAtPlay | texelsPerPixelAtArrival | decalStretchedOver1_5SquareMeters | worstTileStretch | tangentFaults |
|---|---|---|---|---|---|---|---|---|---|
| Keel | hull panel |  | 0.29 | 30.3 | 2.9 | 2.0 | 3056.1 | panel radiator fins x3.3 over 2578 m2 | 0 |
| DepotTier | hull panel |  | 0.151 | 65.6 | 16.0 |  | 268.9 | panel access panel x7.4 over 13 m2 | 0 |
| DepotTank | hull panel truss | truss | 0.052 | 207.3 | 50.5 |  | 11.0 | panel access panel x2.0 over 11 m2 | 0 |
| ShipyardEnd | hull panel |  | 0.155 | 83.4 | 13.8 |  | 562.2 | hull ribbed x6.3 over 379 m2 | 0 |
| ShipyardBay | hull panel |  | 0.057 | 119.6 | 19.8 |  | 196.7 | panel four dark panels x5.2 over 7 m2 | 0 |
| HabitatRing | hull panel glass |  | 0.139 | 84.3 | 19.4 |  | 705.8 | panel access panel x6.8 over 69 m2 | 0 |
| DockHub | hull panel |  | 0.166 | 138.4 | 23.2 |  | 147.2 | panel access panel x4.9 over 53 m2 | 0 |
| DockArm | hull panel accent |  | 0.139 | 137.1 | 22.5 |  | 381.6 | accent dark machine x4.8 over 23 m2 | 0 |
| CommandCore | hull panel accent |  | 0.235 | 47.2 | 4.1 | 0.3 | 5135.4 | panel access panel x11.5 over 515 m2 | 0 |
| CommandDeck | hull panel |  | 0.12 | 69.3 | 11.0 |  | 1325.3 | hull blank+trace x10.5 over 157 m2 | 0 |
| CommandCap | hull panel |  | 0.274 | 47.9 | 4.3 | 0.7 | 1001.9 | hull blank+trace x2.0 over 981 m2 | 0 |
| LabCore | hull panel |  | 0.268 | 97.3 | 15.7 |  | 207.7 | panel access panel x5.2 over 57 m2 | 0 |
| LabBoom | panel |  | 0.116 | 173.3 | 27.9 |  | 14.3 | panel ribbed x2.2 over 5 m2 | 0 |
| ArrayMast | hull truss | truss | 0.018 | 162.9 | 26.3 |  | 0.0 | hull caution hatch x1.5 over 17 m2 | 0 |
| ArrayTip | hull panel |  | 0.066 | 266.2 | 42.1 |  | 28.8 | hull thermal grille x6.2 over 2 m2 | 0 |
| Collar | hull panel |  | 0.033 | 248.6 | 23.6 | 13.16 | 39.5 | hull access panel x8.7 over 40 m2 | 0 |
| BuildFrame | hull panel |  | 0.042 | 118.0 | 16.2 |  | 31.0 | hull access panel x2.0 over 31 m2 | 0 |
| ShieldField |  |  | 0.0 | 0.0 |  |  | 0.0 |  | 0 |
| ShieldCoil | panel |  | 0.057 | 217.0 | 84.7 |  | 226.2 | panel access panel x3.0 over 226 m2 | 0 |
| SeatShip | hull panel glass accent |  | 0.2 | 108.3 | 17.5 | 0.64 | 115.8 | panel dark machine x8.0 over 10 m2 | 0 |
| SurveyShip | hull panel glass accent |  | 0.186 | 64.3 | 11.2 | 22.81 | 520.8 | panel ribbed x3.1 over 142 m2 | 0 |
| GuardShip | hull panel glass truss | truss | 0.272 | 44.4 | 6.9 |  | 753.7 | panel access panel x5.4 over 73 m2 | 0 |
| Freighter | hull panel glass accent |  | 0.323 | 50.6 | 10.6 |  | 220.1 | panel access panel x5.2 over 14 m2 | 0 |
| Settler | hull panel truss | truss | 0.158 | 37.6 | 6.0 |  | 3620.2 | panel access panel x44.7 over 270 m2 | 0 |
| Trader | hull panel glass |  | 0.074 | 65.7 | 9.8 |  | 256.4 | panel ribbed x21.4 over 200 m2 | 0 |
| Raider | hull panel glass |  | 0.167 | 85.1 | 67.4 |  | 581.7 | hull caution hatch x9.1 over 9 m2 | 0 |
| Exhaust |  |  | 0.0 | 0.0 |  |  | 0.0 |  | 0 |

## Lights, origin

| part | lights | lightClearanceMinMeters | geometryAboveTopMeters | geometryBelowOriginMeters | boxCentre |
|---|---|---|---|---|---|
| Keel | 6 | 0.658 | 0.0 | -0.0 | 0.0 22.0 0.0 |
| DepotTier | 0 |  | 0.0 | -0.0 | 0.0 10.0 0.0 |
| DepotTank | 8 | 0.598 |  |  | 14.065 10.385 0.0 |
| ShipyardEnd | 0 |  | 0.0 | -0.0 | 0.0 1.5 0.0 |
| ShipyardBay | 8 | 1.299 | 0.276 | 0.276 | 0.0 21.0 0.0 |
| HabitatRing | 8 | 0.764 | 0.0 | -0.0 | 0.0 6.5 0.0 |
| DockHub | 0 |  | 0.0 | -0.0 | 0.0 6.0 0.0 |
| DockArm | 2 | 1.715 |  |  | 32.095 6.0 0.0 |
| CommandCore | 4 | 0.671 | 0.0 | -0.0 | 0.0 18.0 4.186 |
| CommandDeck | 4 | 1.02 | 0.0 | -0.0 | 0.0 6.0 0.0 |
| CommandCap | 0 |  | 7.2 | -0.0 | 0.0 7.6 0.0 |
| LabCore | 0 |  | 0.0 | -0.0 | 0.0 12.0 0.0 |
| LabBoom | 3 | 0.721 |  |  | 7.5 0.0 0.0 |
| ArrayMast | 4 | 0.644 | 0.175 | -0.0 | 6.448 12.087 0.0 |
| ArrayTip | 0 |  | 0.0 | 0.087 | 0.0 19.957 0.0 |
| Collar | 0 |  | 0.0 | -0.0 | 0.0 7.0 0.0 |
| BuildFrame | 0 |  | 0.4 | 0.4 | 0.0 10.0 0.0 |
| ShieldField | 0 |  |  |  | 0.0 300.0 0.0 |
| ShieldCoil | 0 |  |  |  | 0.0 0.0 0.0 |
| SeatShip | 4 | 0.547 |  |  | 0.0 0.0 0.0 |
| SurveyShip | 4 | 0.4 |  |  | 0.0 0.0 0.0 |
| GuardShip | 4 | 0.732 |  |  | 0.0 0.0 0.0 |
| Freighter | 4 | 0.822 |  |  | 0.0 0.11 0.0 |
| Settler | 8 | 1.418 |  |  | 0.0 0.0 0.0 |
| Trader | 6 | 0.583 |  |  | 0.0 1.111 0.0 |
| Raider | 8 | 0.253 |  |  | 0.0 0.0 0.0 |
| Exhaust | 0 |  |  |  | 0.0 0.0 -2.865 |
