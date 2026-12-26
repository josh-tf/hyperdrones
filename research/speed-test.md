# Drone speed test (2026-12-26)

Vanilla ports and drones on a dedicated server, changed one at a time before spawning; 3 km apart on the ground, batteries, a cargo that stacks to 200.
`d` divides docking and takeoff time, `s` multiplies flight and travel speed. The game's drone: 9 slots, 28 s to dock, 23 s to take off.

| Change | Round trip | Items a minute |
| --- | --- | --- |
| none | 230.9 s | 468 |
| none, 1.5 km | 210.4 s | 513 |
| d5 | 159.7 s | 676 |
| d25 | 142.0 s | 761 |
| s2 | 189.9 s | 569 |
| s4 | 160.3 s | 674 |
| s8 | 147.1 s | 734 |
| d5 s2, 36 slots | 125.9 s | 3,432 |
| d5 s4, 36 slots | 80.6 s | 5,362 |
| d25 s8, 90 slots | 47 s | ~22,900 |
| d25 s16, 90 slots | 34.4 s | ~31,400 |

Landings stayed exact at every speed. Transfer while docked is instant (`mTransferSpeed` 0), even for 90 slots. Test ports in the air
gave wrong times: drones dive to about 40 m.
