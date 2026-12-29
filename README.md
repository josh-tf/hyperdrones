# Hyperdrones

![Hyperdrones](docs/media/banner.png)

An unofficial [Satisfactory](https://www.satisfactorygame.com/) mod: faster drones with larger loads and advanced multi-stop routes. Drone ports and drones come in six tiers plus the Flux. They carry up to 20 times as much, fly up to 16 times as fast, and one drone can serve up to 32 ports: in turn, or wherever stock is lowest.

Built for Satisfactory 1.2.6 (CL520140) with SML 3.12.1. Windows client, plus Windows and Linux dedicated servers. In beta.

## Get started

1. Research **Hyperdrones Mk.1** in the MAM's **Hyperdrones** tree.
2. Build a **Hyper Drone Port** and place a **Hyperdrone** on it. They have their own sections in the build menu, after the game's **Vehicles**.
3. Put fuel and cargo in the port, as with the game's.
4. Use the port (the interact key), press **Add** on each port to fly to, then **Save**.

![Hyperdrones Mk.1 to Mk.6 and the Flux: 18 to 180 stacks a trip, at 1.5 to 16 times the speed](docs/media/lineup-drones.png)

| Tier | Stacks a trip | Speed | Landing and takeoff | Port power |
| --- | --- | --- | --- | --- |
| Vanilla | 9 | 1× | 51 s | 100 MW |
| Mk.1 | 18 | 1.5× | 34 s | 150 MW |
| Mk.2 | 27 | 2× | 26 s | 200 MW |
| Mk.3 | 36 | 3× | 20 s | 300 MW |
| Mk.4 | 54 | 4× | 17 s | 450 MW |
| Mk.5 | 72 | 6× | 15 s | 650 MW |
| Mk.6 | 90 | 8× | 13 s | 900 MW |
| Flux | 180 | 16× | 13 s | 1,800 MW |

A port stores two of its own tier's loads each way. A trip burns the same fuel as the game's drone, whatever the tier. Any drone fits any port, and vanilla ports can be stops.

![Hyper Drone Ports Mk.1 to Mk.6 and the Flux: 150 to 1,800 MW](docs/media/lineup-ports.png)

**Upgrading a port.** Aim a Hyper port at another tier, or at a vanilla port, and build it right there. It keeps its name, belts, power, contents, drone and route, and other ports' routes still lead to it. The drone stays the tier it was: build a higher one for more speed.

Ports and drones carry lights in their tier's colour, more of them on each tier. Mk.5 drones and up also have extra engines.

## Routes

![The route window of a Hyper Drone Port, with four stops](docs/media/route.png)

A route belongs to a Hyper port and is flown by that port's drone.

| Setting | What it does |
| --- | --- |
| Drop off, Pick up, Both | what the drone does at that stop. On a trip only to pick up, it leaves its home port's cargo behind |
| Items to keep | the stop is skipped once its port holds that many, counting what drones are already bringing |
| Next stop | **In turn** goes down the list. **Lowest stock** goes where it is most needed |
| Wait for a load of (%) | the drone stays home until it can leave with that much of its cargo, or that much waits at a stop to pick up from. **Full load** sets 100% and no time limit |
| But no longer than (s) | the longest it waits for that load |

- **Items to keep, left blank:** the stop is skipped while its port has no room for the load.
- **Items to keep, filled in:** leave room for a load above that number. The game keeps a drone on the pad until all of its cargo fits.
- **Something to pick up:** that stop is visited even when it needs nothing dropped off.
- **A waiting drone makes way:** if another drone wants to land at its home port, it flies to its next stop without cargo and comes back.
- **No stops:** the port works as the game's does. **Port menu** opens the game's own window, for its inventory, fuel and name.

## Costs

| Tier | Port | Research |
| --- | --- | --- |
| Mk.1 | 20 Heavy Modular Frame, 20 Computer, 100 Alclad Aluminum Sheet, 100 Aluminum Casing | 50 Heavy Modular Frame, 100 Computer, 200 Alclad Aluminum Sheet, 200 Aluminum Casing |
| Mk.2 | 10 Fused Modular Frame, 10 Supercomputer, 10 Turbo Motor, 200 Steel Pipe | 50 Fused Modular Frame, 50 Supercomputer, 50 Turbo Motor, 500 Steel Pipe |
| Mk.3 | 20 Fused Modular Frame, 50 Ficsite Trigon, 25 Time Crystal, 5 Superposition Oscillator | 200 Ficsite Trigon, 100 Time Crystal, 50 Superposition Oscillator |
| Mk.4 | 20 Fused Modular Frame, 10 Cooling System, 10 Radio Control Unit, 50 SAM Fluctuator | 50 Fused Modular Frame, 100 Cooling System, 50 Radio Control Unit, 250 SAM Fluctuator |
| Mk.5 | 25 Fused Modular Frame, 50 Dark Matter Crystal, 10 Pressure Conversion Cube, 5 Neural-Quantum Processor | 200 Dark Matter Crystal, 50 Pressure Conversion Cube, 50 Neural-Quantum Processor |
| Mk.6 | 50 Fused Modular Frame, 100 Dark Matter Crystal, 10 Singularity Cell, 10 Neural-Quantum Processor, 10 Superposition Oscillator | 100 Singularity Cell, 100 Neural-Quantum Processor, 100 Superposition Oscillator, 250 Fused Modular Frame |
| Flux | 50 Fused Modular Frame, 200 Dark Matter Crystal, 20 Singularity Cell, 20 Neural-Quantum Processor, 20 Superposition Oscillator | 200 Singularity Cell, 200 Neural-Quantum Processor, 500 Dark Matter Crystal, 200 Superposition Oscillator |

A drone costs half its port's parts, rounded up. Each research unlocks that tier's port and drone, and leads to the next.

**Costs.** Each save has a **Research and build costs** setting, under pause menu > **Mod Savegame Settings**. It applies straight away, to every player:

- **Standard:** the costs above. Changes other mods make to them, such as ContentLib patches, are kept.
- **Early game:** parts you can make much sooner, in the table below.
- **Free:** no parts needed. Research is still done in order.

| Early game | Research (MAM) | Port (a drone costs half) |
| --- | --- | --- |
| Mk.1 | 50 Modular Frame, 50 Motor, 200 Steel Beam | 20 Modular Frame, 20 Motor, 100 Steel Beam |
| Mk.2 | 100 Modular Frame, 100 Motor, 100 Encased Industrial Beam | 30 Modular Frame, 30 Motor, 60 Encased Industrial Beam |
| Mk.3 | 25 Heavy Modular Frame, 100 Motor, 200 Encased Industrial Beam | 10 Heavy Modular Frame, 40 Motor, 100 Encased Industrial Beam |
| Mk.4 | 50 Heavy Modular Frame, 50 Computer, 200 Plastic | 20 Heavy Modular Frame, 20 Computer, 100 Plastic |
| Mk.5 | 50 Heavy Modular Frame, 100 Computer, 200 Alclad Aluminum Sheet | 30 Heavy Modular Frame, 40 Computer, 100 Alclad Aluminum Sheet |
| Mk.6 | 100 Heavy Modular Frame, 100 Computer, 300 Alclad Aluminum Sheet | 40 Heavy Modular Frame, 60 Computer, 200 Alclad Aluminum Sheet |
| Flux | 100 Heavy Modular Frame, 200 Computer, 300 Alclad Aluminum Sheet, 300 Aluminum Casing | 60 Heavy Modular Frame, 80 Computer, 200 Alclad Aluminum Sheet, 200 Aluminum Casing |

Dismantling gives back what a building costs at the time, not what you paid.

**Power use.** In the same place, **Power use (%)** sets how much power the drone ports draw, from 0 to 200% of the figures above. It is 100% unless you change it, and also applies straight away, to every player. At 0% they draw next to nothing, but still need a power line.

## Settings

Pause menu > **Mods** > **Hyperdrones**. It is your own game's preference and changes nothing for other players.

| Setting | Default | What it does |
| --- | --- | --- |
| Show in the Hyper build menu tab | off | Off: ports and drones are beside the game's own. On: they move to a **Hyper** tab, shared with the other Hyper mods when installed. |

## Good to know

- The port menu's trip statistics start again each time the drone changes stop, so they stay empty on a route with several stops.
- Routes are not copied by Blueprints or by copy and paste.

## Before you uninstall

Empty your Hyper Drone Ports first, then dismantle them and their drones. They, their cargo and their routes go with the mod. Vanilla ports are not changed.

[Report a problem](https://github.com/josh-tf/hyperdrones/issues)

Use the same mod version on host and clients, and keep a backup of saves you test with.

## Works with

None of these are needed, but they work well together:

- **[Hypermonitors](https://github.com/josh-tf/hypermonitors)**: a monitor on a Hyper Drone Port shows the items its drones bring and take, where its drone is, and how long a round trip takes.

## Help translate

Hyperdrones follows your game's language: English and 12 more. They are machine translations, so corrections are welcome. See [translations](translations/README.md).

## See also

Hyperdrones is part of **[the Hyper series](https://github.com/josh-tf/hyper-series)**. That page shows all the mods and how they work together.

- **[Hyperbelt](https://ficsit.app/mod/Hyperbelt)** ([GitHub](https://github.com/josh-tf/hyperbelt)): six tiers of belt and lift plus the Flux, up to 240,000 items a minute.
- **[Hyperpipes](https://ficsit.app/mod/Hyperpipes)** ([GitHub](https://github.com/josh-tf/hyperpipes)): six tiers of pipe plus the Flux, up to 60,000 m³ of fluid a minute.
- **[Hypermachines](https://ficsit.app/mod/Hypermachines)** ([GitHub](https://github.com/josh-tf/hypermachines)): every production machine, extractor and generator in six tiers plus the Flux, up to 240,000 items a minute.
- **[Hyperdepot](https://ficsit.app/mod/Hyperdepot)** ([GitHub](https://github.com/josh-tf/hyperdepot)): more out of the Dimensional Depot, with belts in and out of it, one-key upload and restock.
- **[Hypermonitors](https://github.com/josh-tf/hypermonitors)**: monitors for belts, pipes, machines, power and drone ports, and screens that list them all. From 0.2.0 one on a Hyper Drone Port shows where its drone is and what it moves.
- **[Teleport Logistics](https://ficsit.app/mod/TeleportLogistics)** ([GitHub](https://github.com/josh-tf/teleport-logistics)): send items and fluids between distant factories, and travel between your outposts.
- **[Hypertweaks](https://ficsit.app/mod/Hypertweaks)** ([GitHub](https://github.com/josh-tf/hypertweaks)): 27 quality of life settings, all off until you change one.
- **[Hyperspawner](https://ficsit.app/mod/Hyperspawner)** ([GitHub](https://github.com/josh-tf/hyperspawner)): item and fluid spawners and sinks, for testing.

## Development

```sh
bash scripts/build.sh
```

It needs the Satisfactory modding toolchain and makes the release zips in `dist/`.

`scripts/self-test.sh` builds a version for the Linux dedicated server, into `out/Hyperdrones`, that checks the mod in the game. It takes its content from the last full build, so run `scripts/build.sh` first. Never ship that build.

1. Copy `out/Hyperdrones` into the server's `FactoryGame/Mods`, turn off the server's auto-pause and start a new game. Never use a save you care about.
2. After about five minutes the server's log has `SELFTEST pass` and `FAIL` lines, then `SELFTEST done`. Save, load that save, and it checks the routes again, up to `SELFTEST loaded`.

[How it works](docs/design.md) · [Models and icons](docs/models.md) · [Translations](translations/README.md)

## Credits

The lights and engines are made for this mod and sit on the game's own drone and port. Satisfactory and FICSIT belong to Coffee Stain.

[MIT](LICENSE)
