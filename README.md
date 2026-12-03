# Follow Terrain

<img src="logo.png" alt="Follow Terrain" width="400">

Adds a **Follow Terrain** option to conveyor belts, pipes, hypertubes and railway tracks. Press **Alt + T**
while placing one, switch Follow Terrain on in the Build Options panel, and drag it across a hill: it
drapes over the ground instead of cutting straight through it.
Also increases the maximum length of belts, pipes, hypertubes and rails, and the maximum height of
conveyor lifts, with a configurable multiplier that defaults to **8×**.
An optional setting also lets you place these lines and their supports on uneven surfaces.

## Features

- **Allow uneven surfaces:** optionally remove the “Surface is too uneven” restriction for belts,
  conveyor lifts, pipes, hypertubes, railway tracks and their supports. Includes standalone and
  automatically placed supports, stackable supports, and belt, pipe and hypertube wall/ceiling supports.
  Works in every build mode.
- **Longer placements:** belts, pipes, hypertubes and rails default to **8×** their normal maximum
  segment length, and conveyor lifts to **8×** their normal maximum height, in every build mode.
  A rail longer than the normal limit is built as a chain of joined pieces, each within that limit.
  This also applies to automatically placed lifts. Change **Maximum length multiplier** (1–32×) under
  **Mods → Terrain Belts → settings**. The new value applies when you start a new placement;
  existing built segments are unchanged. Use matching settings on all players and the server.
- **Build Options panel:** press **Alt + T** at any time to open a small panel of options that change
  how the build modes behave. Click an option, or press its number, to switch it on or off; **Esc**,
  **Alt + T** or a click outside the panel closes it. The options are Follow Terrain, Avoid Collisions and Attachments.
- **Follow Terrain:** while it's on, the *Default*, *Straight* and *Curve* build modes follow the ground:
  the route keeps the shape that mode gives it from above (a straight belt stays straight), and only the
  height changes, so it hugs the slope. Pipe shape modes (*Noodle*, *2D*, *Horizontal to Vertical*) stay
  vanilla. It stays on between placements until you switch it off or restart the game.
  The build gun's key hint bar shows *Build Options: Follow Terrain* while it's on, and *Build Options*
  while it's off. Rebind the key under *Options > Controls > Terrain Belts*.
- **Attachments:** where a belt, lift, pipe or hypertube passes straight through a foundation or wall, the
  matching hole goes in with it: a floor hole for a lift or vertical pipe, a wall hole for a belt or pipe.
  The holes cost what they normally do and are built with the rest, including for the lifts and belt
  pieces of an automatic lift. With Avoid Collisions also on, routes
  still go over or round walls first; switch it off to go straight through.
- **Avoid Collisions:** Follow Terrain that also goes over buildings. Belts (with their automatic lifts),
  pipes and hypertubes rise over foundations, walls, machines, other belts and pipes as well as terrain and
  rocks, with the same slope, bend and clearance rules. Whatever the belt or pipe connects to at either end
  (a machine port, support, merger, floor hole, the belt you are continuing) is left alone, and buildings
  within about 1 m of an end only count up to the height that end can climb to. A raised platform with at
  least 4 m of open space under it is passed under, like a rock arch. Railway tracks just follow the
  terrain. Turning it on is enough; Follow Terrain doesn't have to be on as well.
  Where a building is too tall to rise over (a wall with the end right behind it), the route goes round it
  instead, with corners no tighter than the belt or pipe allows. Only where there is no way round either is the
  placement blocked with a message. Use a wall hole there.
  An automatic lift never climbs through a foundation or other building unless Attachments is on to put a
  floor hole in; without it, the belt is shaped another way or blocked.
- **Respects slope and curvature limits:** slopes are capped at the belt's or pipe's maximum incline, and
  bumps are smoothed so the result passes the game's own curvature checks. Where the ground is too steep,
  the line is lifted rather than sunk, so it never ends up underground.
- **Automatic conveyor lifts:** when a belt meets a slope too steep for it, a conveyor lift is placed
  there and the belt carries on from the other end. Belt, lift and second belt are built and charged as
  one placement.
- **Pipe steps:** on big steep drops, pipes get a vertical riser instead of a long ramp.
- **Better Straight pipe build mode:** pipes and hypertubes get a *Better Straight* mode that builds
  only level and vertical runs joined by clean 90 degree bends, like *Straight* extended into the
  vertical. While placing the end, scroll to choose whether the pipe arrives straight on or a quarter
  turn left or right. When no square route fits, it falls back to the vanilla auto route. By default
  it takes vanilla *Straight*'s place in the build mode list; turn off **Better Straight replaces
  vanilla Straight** to keep both. (Moved here from Vertical Fixes.)
- **Snapping still works:** the ends of the line are never moved, so snapping to machines, poles and
  other belts behaves as it does in vanilla.
- **Falls back to vanilla:** if a draped shape can't be placed, you get the vanilla shape instead of an
  invalid hologram.

Railway tracks have no build modes of their own, so for them the toggle applies to every placement.

## Settings

Open **Mods → Terrain Belts → settings** to configure:

| Setting | Default | Effect |
| --- | --- | --- |
| **Allow uneven surfaces** | On | Removes the uneven-surface placement restriction immediately, including during an active placement. |
| **Better Straight replaces vanilla Straight** | On | Pipes and hypertubes: puts Better Straight in vanilla Straight's place. Off keeps both modes. Applies to the next pipe you pick up. |
| **Maximum length multiplier** | 8× | Adjusts maximum segment length and conveyor lift height from 1–32×. Long rails are built in pieces. Applies when you start a new placement. |

Allowing uneven surfaces keeps the other placement checks, including slope, curvature, snapping,
collision and Follow Terrain's pipe ground-clearance checks. It does not change existing buildings.
Settings are shared across your saves. Use matching values on every player and the server in multiplayer.

## Multiplayer

Every player needs the mod. **Multiplayer and dedicated servers have not been tested yet.** If
something misbehaves for clients, please open an issue.

## Known limitations

- Under overhangs and in caves the line goes under, unless going over climbs clearly less (a belt
  placed along the top of a rock arch stays on top). It only passes under where there's at least
  4 m of open space over the floor.
- On hilly ground, railway tracks can only rise, so they may end up raised well above the ground.
- Blueprints and the blueprint designer are not supported yet.

Source: https://github.com/leanwrldd/FollowTerrain
