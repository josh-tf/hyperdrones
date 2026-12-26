# Hyperdrones design

Drone ports and drones in Mk.1 to Mk.6 and a Flux, and routes for the Hyper ports.

## Tiers

Each tier is a port (`Build_HyperDronePort<tier>`) and a drone (`BP_HyperDrone<tier>`), Blueprint children of the game's. The table is
`TierRows` in `Hyperdrones.cpp`: cargo slots, speed, how much shorter docking is, and the port's power. A port stores two drone loads each
way. Any drone fits any port, vanilla ones included; the drone's tier sets its cargo, speed and docking time. Fuel per trip is the game's.

The numbers were measured before anything was built (`research/speed-test.md`): cargo and docking time matter more than speed.
Docking and the flight down to a port still stop at 4 times the game's pace: at 25 times, landings looked broken in the game (2026-12-26).

The Flux is the top tier, with no typed rate: how much a drone carries depends on the distance, so there is no rate to type.

## Looks

The game's models with our parts on top, made by `scripts/make-models.py`. A port's parts are in its Blueprint. A drone's are one mesh per bone
they move with (`SM_HyperDrone<tier>_<bone>`: both wings, and the body from Mk.4), which each client attaches in `AddParts`. The build gun's
preview of a drone doesn't show them. `scripts/render-looks.py` renders a tier in the game's textures.

## Routes

Using a Hyper port opens its route. A route is a list of ports for the drone whose home it is. With no stops the port works as the
game's does, through its own window ("Port menu").

- **Order:** take turns down the list, or go where stock is lowest against its target.
- **Keep:** a stop with a target is skipped while the items in its port, and on drones on their way there, reach it. A stop with none is skipped while
  the load doesn't fit, or half its storage for a bigger drone's: the game keeps a drone on the pad until all its cargo is unloaded.
- **Cargo:** drop off, pick up or both. A drone in the game always does both: it unloads, then takes back whatever the port sends. A stop with
  items to pick up needs a trip even when its stock is full; that trip leaves home empty.
- **Departure:** wait for a load of at least this much of the drone's cargo, but no longer than so many seconds (0: no limit).

How it works: the game pairs a port with one destination. The subsystem pairs the home port with the next stop while the drone is landing
at home, the only moment the test runs found safe (`research/routing-test.md`): the destination is fixed for the trip once it has docked,
and changing it in the air sends the drone home still loaded. To hold a drone, the port is paired with nothing. It looks for a trip again about once a second. A held drone blocks its pad, so when another
drone wants to land it makes a trip without cargo.
The game loads a docked drone by itself, so to stop it, a filter on the drone's cargo turns everything away (`SetLoading`).

Routes are kept by `AHyperdronesSubsystem` (saved, and sent to clients for the window) and point at the game's `AFGDroneStationInfo`, which
clients always have.

## Later

Fluids, a pool of drones shared by several ports, copying a route to another port, stock targets that count what is behind the port's belt.
