<!-- ficsit.app listing for Hyperdrones. Short description (max 128 characters):
Faster drones that carry more, and drone ports with routes: many stops, stock targets, pickups and full loads. Mk.1 to Flux.
GitHub repo description:
Unofficial Satisfactory mod: drone ports and drones in six tiers plus the Flux, and routes that let one drone serve many ports.
-->
<img alt="Hyperdrones" src="https://raw.githubusercontent.com/josh-tf/hyperdrones/main/docs/media/banner.png" width="860">

**One drone, many stops.**

Drone ports and drones in six tiers plus the Flux. They carry up to 20 times as much, fly up to 16 times as fast, and one drone can serve up to 32 ports: in turn, or wherever stock is lowest.

## Get started

1. Research **Hyperdrones Mk.1** in the MAM's **Hyperdrones** tree.
2. Build a **Hyper Drone Port** and place a **Hyperdrone** on it. They have their own sections in the build menu, after the game's **Vehicles**.
3. Put fuel and cargo in the port, as with the game's.
4. Use the port (the interact key), press **Add** on each port to fly to, then **Save**.

<img alt="Hyperdrones Mk.1 to Mk.6 and the Flux: 18 to 180 stacks a trip, at 1.5 to 16 times the speed" src="https://raw.githubusercontent.com/josh-tf/hyperdrones/main/docs/media/lineup-drones.png" width="860">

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

<img alt="Hyper Drone Ports Mk.1 to Mk.6 and the Flux: 150 to 1,800 MW" src="https://raw.githubusercontent.com/josh-tf/hyperdrones/main/docs/media/lineup-ports.png" width="860">

**Upgrading a port.** Aim a Hyper port at another tier, or at a vanilla port, and build it right there. It keeps its name, belts, power, contents, drone and route, and other ports' routes still lead to it. The drone stays the tier it was: build a higher one for more speed.

Ports and drones carry lights in their tier's colour, more of them on each tier. Mk.5 drones and up also have extra engines.

## Routes

<img alt="The route window of a Hyper Drone Port, with four stops" src="https://raw.githubusercontent.com/josh-tf/hyperdrones/main/docs/media/route.png" width="860">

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

**Costs too high for where you are?** Each save can switch to **Early game** or **Free** costs with **Research and build costs**, in pause menu > Mod Savegame Settings.

**Too much power, or too little?** **Power use (%)**, in the same place, sets what the ports draw from 0 to 200%.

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

## Good to have

Use the same mod version on the server and every client. Beta: keep a backup of your saves.

The mod follows your game's language: English and 12 more, AI-translated. [Fixes are welcome](https://github.com/josh-tf/hyperdrones#help-translate).

## See also

- **[Hyperbelt](https://ficsit.app/mod/Hyperbelt)**: six tiers of belt and lift plus the Flux, up to 240,000 items a minute.
- **[Hyperpipes](https://ficsit.app/mod/Hyperpipes)**: six tiers of pipe plus the Flux, up to 60,000 m³ of fluid a minute.
- **[Hypermachines](https://ficsit.app/mod/Hypermachines)**: every production machine, extractor and generator in six tiers plus the Flux, up to 240,000 items a minute.
- **[Hyperdepot](https://ficsit.app/mod/Hyperdepot)**: more out of the Dimensional Depot, with belts in and out of it, one-key upload and restock.
- **[Hypermonitors](https://github.com/josh-tf/hypermonitors)**: monitors for belts, pipes, machines, power and drone ports, and screens that list them all. From 0.2.0 one on a Hyper Drone Port shows where its drone is and what it moves.
- **[Teleport Logistics](https://ficsit.app/mod/TeleportLogistics)**: send items and fluids between distant factories, and travel between your outposts.
- **[Hypertweaks](https://ficsit.app/mod/Hypertweaks)**: 27 quality of life settings, all off until you change one.
- **[Hyperspawner](https://ficsit.app/mod/Hyperspawner)**: item and fluid spawners and sinks, for testing.

[Source](https://github.com/josh-tf/hyperdrones) · [Report a problem](https://github.com/josh-tf/hyperdrones/issues)
