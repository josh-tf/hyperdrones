# Example routes

Four routes to copy. The names and numbers are examples, so put in your own.

- [Keep three factories stocked](#keep-three-factories-stocked)
- [Collect from several mines](#collect-from-several-mines)
- [Parts out, products back](#parts-out-products-back)
- [Two drones for one busy factory](#two-drones-for-one-busy-factory)

## Keep three factories stocked

One port makes iron plates, and three factories use them at different speeds. The drone goes where they run low.

![Iron Hub's drone flies to Motor Plant, which has 1,000 of its 4,000 plates. Steel Works has half of its number and Frame Factory nearly all of it.](images/diagram-stock.png)

1. Belt iron plates into **Iron Hub**, and out of the ports at the three factories.
2. Use Iron Hub and **Add** the three ports.
3. Set each to **Drop off**, and type the plates to keep there.
4. Choose **Lowest stock**, and wait for a load of 50%. **Save**.

![The route window: Steel Works 10000, Motor Plant 4000, Frame Factory 2000, all Drop off, Lowest stock, 50%](images/window-stock.png)

Motor Plant has the smallest share of its number, a quarter, so it is next. It doesn't matter that Steel Works is short of more plates.

**Picking the numbers.** Leave room for a load above them, because a drone stays on the pad until all its cargo fits. If the stop's port is the same tier as the drone, half its storage is a safe most. A Mk.4 port stores 108 stacks and its drone brings 54, so 54 stacks of plates, 10,800, is the most to ask for.

## Collect from several mines

Three outposts fill up slowly. One drone empties whichever has a full load.

![Quartz Cave has 36 stacks waiting, a full load, so the drone brings them home. Coal Ridge has 12 and Sulfur Lake 29.](images/diagram-collect.png)

1. At each mine, belt the ore into a drone port. It needs power, but no drone and no fuel.
2. At home, belt the port's output into storage.
3. Use the home port, **Add** the mines and set each to **Pick up**.
4. Click **Full load**, then **Save**.

![The route window: three Pick up stops, In turn, Full load, and the line Waiting for a big enough load](images/window-collect.png)

The drone waits at home until one mine has a full load, 36 stacks for a Mk.3. A mine's port with something in every slot counts too, even when that is less than the drone can carry.

If a mine is so slow that you don't want to wait, type a time under **BUT NO LONGER THAN (S)**. After that the drone fetches what there is.

## Parts out, products back

One drone carries plates to a factory and brings its motors home, with cargo both ways.

![Iron plates fly from Iron Hub to Motor Plant, and motors fly back](images/diagram-swap.png)

1. At **Iron Hub**, belt plates in and motors out.
2. At **Motor Plant**, belt plates out and motors in.
3. Use Iron Hub, **Add** Motor Plant and leave it on **Both** and **Until full**.
4. Wait for a load of 80%, but no longer than 300 seconds. **Save**.

![The route window: one stop on Both, Until full, 80% and 300 seconds](images/window-swap.png)

The drone leaves when it can take 80% of a load of plates, or when that many motors are waiting. If neither happens in five minutes it goes with what there is.

If Motor Plant has no room for more plates, the drone still flies for the motors. It leaves the plates at home, so it doesn't get stuck on a full port.

## Two drones for one busy factory

When one drone can't keep up, give a second home port a route to the same stop.

![Iron Hub's drone is on its way to Motor Plant with 10,800 plates. North Outpost's drone waits, as those will be enough.](images/diagram-share.png)

1. Set up a route to the factory from each home port, on **Drop off**.
2. Type the same items to keep in both, such as 10,000.

Cargo in the air counts as delivered. Here the factory has 2,000 plates and 10,800 are coming, so the second drone stays home until stock really drops below 10,000.
