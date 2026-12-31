# Routes

A route is a list of ports for one drone to serve. It belongs to a Hyper Drone Port, the drone's **home**. Any other drone port can be a stop, the game's own included.

## Your first route

1. Research **Hyperdrones Mk.1** in the MAM's **Hyperdrones** tree.
2. Build a **Hyper Drone Port Mk.1** and place a **Hyperdrone Mk.1** on it. Connect power.
3. Belt your cargo and fuel into the port. Each has its own input, as in the picture.
4. Build a drone port at each place you want to serve.
5. Use the home port (the interact key, **E** by default). Press **Add** beside each port to fly to, then **Save**.

![The belt side of a Hyper Drone Port: fuel in on the left, cargo in and cargo out on the right, power on the tower](images/port-labels.png)

The stops need no fuel for this drone: it fills up at home. Give your ports short names: long ones are cut off in the list of stops. **Port menu** opens the game's own window, where you set the name and see the cargo and fuel.

![The route window of a new port: no stops yet, and the other ports listed nearest first](images/window-empty.png)

## How a route is flown

The drone comes home after every stop. It doesn't fly from one stop to the next.

![Six flights: home to stop 1 and back, home to stop 2 and back, home to stop 3 and back](images/diagram-trips.png)

So everything it delivers comes from its home port, and everything it picks up ends there. Belt the home port's output away if your drone brings things back.

The next stop is chosen while the drone lands at home. A route you change on the way counts from its next landing. If it is waiting on the pad, it counts within about a second.

## The stops

Each stop has three things to set:

![The route window with four stops](images/window-route.png)

**What the drone does there.** Click the button to change it.

| Button | At the stop | Takes your cargo from home |
| --- | --- | --- |
| **Both** | unloads, then loads what the stop's port is sending | yes, if the stop needs it |
| **Drop off** | unloads and comes back empty | yes |
| **Pick up** | loads what the stop's port is sending | no, it flies there empty |

**The items to keep.** The stop is skipped while its port holds this many. **Pick up** stops don't have it, as nothing is delivered there.

- It counts what was delivered to the port and not yet taken out by its belt, plus what drones are already bringing. Items further down the belt don't count.
- All kinds of items count together.
- A drone brings all it loaded, so a stop can end up above its number by as much as one load.
- Leave it blank (**Until full**) to deliver whenever there is room for the load.

**The order.** ▲ and ▼ move a stop, × removes it.

## Next stop

- **In turn** goes down the list, and passes over stops that need nothing.
- **Lowest stock** goes where it is most needed. A stop with items to keep is judged by how much of that number it has, one without by how full its port is. Where there is something to pick up, more of it waiting makes the stop more urgent. Equal stops take turns.

A stop with something to pick up is visited even when it needs nothing delivered. The drone then leaves home empty.

## When to leave

| Setting | Blank | Most |
| --- | --- | --- |
| **WAIT FOR A LOAD OF (%)** | **Any**: it doesn't wait | 100 |
| **BUT NO LONGER THAN (S)** | **No limit** | 3600, an hour |

The load is a share of the drone's cargo space, counted in full stacks. Two things meet it: that much cargo at home for a stop that needs it, or that much waiting at a stop to be picked up. A port with something in every slot always counts as enough, so a small port can't hold up a large drone.

**Full load** sets 100% with no time limit. Click it again to clear both.

With the load blank, the drone flies even with nothing to carry, and that uses fuel. A small number such as 10 stops that.

## The orange line

It says what the route is doing now.

| Line | Meaning |
| --- | --- |
| **Serving Steel Works** | its trip is to that port |
| **Waiting for a big enough load.** | a stop needs a trip, but there isn't enough to carry |
| **Waiting: every stop has what it needs.** | nothing to do until stock drops |
| **This port has no drone. Build one on it.** | the route is kept, and starts once there is a drone |
| **No route: works as a vanilla port. Add stops to make one.** | the game's own rules apply |

## Good to know

- **A waiting drone makes way.** If another drone wants to land at its home port, it flies to its next stop without cargo and comes back.
- **Several routes can share a stop.** Loads on their way are counted, so two drones don't fill the same gap. Pickups are not: two drones may go for one load.
- **Dismantling a stop** removes it from every route. A route with no stops left is gone, and its port works as the game's does.
- **Routes are not copied** by blueprints or by copy and paste.
- **Leave without saving** with **Cancel**, the interact key or Esc.
- **Without the mouse:** Tab moves between its buttons and fields, and Enter or Space presses the button with the white outline.
