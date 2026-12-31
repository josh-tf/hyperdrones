# FAQ

## My drone doesn't leave

Use its home port and read the orange line in the route window.

- **Waiting for a big enough load.** There isn't enough cargo yet. Lower **WAIT FOR A LOAD OF (%)**, or type a time under **BUT NO LONGER THAN (S)**.
- **Waiting: every stop has what it needs.** Each stop has its items to keep, or no room for a load. Check that the belts out of those ports are moving.
- **Serving** a port, but it stays on the pad: press **Port menu** and check the fuel, the power, and that there is room for what it brought home.
- **This port has no drone. Build one on it.** Do that. A drone that visits doesn't count.

## It sits at a stop and won't come home

A drone stays on the pad until all its cargo fits in the port. Take more out of that port, build a larger tier over it, or lower the items to keep. [Picking the numbers](Example-Routes#keep-three-factories-stocked) shows how much room to leave.

## One stop gets nothing

- On **Lowest stock**, others may always need it more. Give it a higher number to keep, or use **In turn**.
- Its number may be reached by the wrong items: all kinds in the port count together.
- It may be on **Pick up**, which delivers nothing.

## It flies empty

That is normal on the way to a pickup, and when it makes way for another drone. If it happens on other trips, set **WAIT FOR A LOAD OF (%)** to 10 or more.

## Can one drone carry different items?

Yes. It loads whatever its port holds, so a mixed belt gives a mixed load. A route can't choose which item goes to which stop. Use a port for each item if that matters.

## Can it fly from stop to stop?

No, it comes home after each one. See [how a route is flown](Routes#how-a-route-is-flown).

## Can the game's drone and port use routes?

A route needs a Hyper Drone Port as its home. The drone on it can be any tier, the game's included, and so can the stops. You can [build a Hyper port over your old one](Tiers-and-Costs#upgrading).

## How do I stop a route?

Remove its stops with × and press **Save**. The port goes back to the game's own rules. Its drone keeps its last destination until you pick another under **Port menu**.

## What settings are there?

For the save, under pause menu > **Mod Savegame Settings**. These apply straight away, to every player:

| Setting | Default | What it does |
| --- | --- | --- |
| **Research and build costs** | **Standard** | see [costs](Tiers-and-Costs#cheaper-or-free) |
| **Power use (%)** | 100 | how much power the drone ports draw, from 0 to 200% of their normal figures. At 0% they draw next to nothing, but still need a power line |

For your own game, under pause menu > **Mods** > **Hyperdrones**:

| Setting | Default | What it does |
| --- | --- | --- |
| **Show in the Hyper build menu tab** | off | Off: the ports and drones have their own sections after the game's vehicles. On: they move to a **Hyper** tab, which the other Hyper mods share |

## Does it work on a dedicated server?

There are builds for Windows and Linux servers, and the mod's own tests run on one. Install the same version on the server and every client. Please [report](https://github.com/josh-tf/hyperdrones/issues) what goes wrong.

## What if I uninstall the mod?

Its ports and drones go, with their cargo and routes. Before you uninstall, empty your Hyper Drone Ports, then dismantle them and their drones. The game's own ports are not changed.

## Can I use it in my language?

Yes: it follows your game's language, English and 12 more. They are machine translations, and [corrections are welcome](https://github.com/josh-tf/hyperdrones/blob/main/translations/README.md).
