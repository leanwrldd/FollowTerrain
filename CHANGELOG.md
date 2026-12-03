# Changelog

## 1.2.6

### Added
- Better Straight pipe build mode, moved here from Vertical Fixes. Level and vertical runs with
  clean 90 degree bends, and scroll to choose which way the end faces. Bends between a level and a
  vertical run use a 2 m radius so they no longer look kinked. It replaces vanilla Straight by
  default; turn that off under Mods > Terrain Belts.
- **Avoid Collisions** build option, in the Alt + T panel. It works like Follow Terrain, but
  belts, pipes and hypertubes also rise over buildings: foundations, walls, machines, other belts
  and pipes. Whatever the belt or pipe connects to at either end is left alone. Railway tracks just
  follow the terrain.
  Where a building is too tall to rise over, the route goes round it instead, keeping clear of it
  with rounded corners. Only where there is no way round either is the placement blocked.
  An automatic lift doesn't climb through a foundation or other building unless Attachments is
  on to put a floor hole in.
- **Attachments** build option, in the Alt + T panel. Where a belt, lift, pipe or hypertube goes
  straight through a foundation or a wall, the matching hole is placed with it: a lift or pipe
  floor hole in a foundation, a conveyor or pipe wall hole in a wall. The holes are paid for and
  built along with the rest, and only holes you have unlocked are used. The belt or pipe runs
  through the hole rather than connecting to it. Works with any build mode.
  The lifts and belt pieces of an automatic lift get their holes too.

### Changed
- **Alt + T now opens a Build Options panel** instead of flipping Follow Terrain straight away.
  It opens at any time, not only while building, so options can be set before the build gun is out.
  Click an option, or press its number, to switch it on or off; Esc, Alt + T or a click outside
  closes it. Later options that tweak how the build
  modes behave will go here too. A key you rebound for the old toggle carries over.
- The key hint now reads *Build Options*, followed by any options that are on.

### Fixed
- A belt starting from an existing belt or lift at the foot of a hill got no lift and stayed too
  steep. The lift now stands a few metres up the slope and the belt climbs to it, clipping the bank
  if it has to. The same goes for a belt ending at the foot of a drop.
- Trains derailed where a railway track built longer than the normal limit met the next track,
  such as a station's platform. A rail dragged past the normal limit is now built as a chain of
  joined pieces, each within it. Rebuild any over-length track to stop the derailing.
- Ground right beside either end of a belt, too close to climb over, no longer rejects the whole
  route or its lift. The belt clips that spot, as vanilla belts do.
- A belt up a stepped cliff got no lifts at all when a lift's foot landed in a dip at the base of
  the next step, below the ledge before it. That lift now stands high enough for the belt to reach
  it from the ledge.
- A lift climbing to a belt's end could stand up to about 2 m taller than that end, so the belt
  humped back down to it. Where the belt can run level from the lift to the end, the lift's top
  now meets the end's height.


## 1.2.5

### Fixed
- Starting a belt from another belt didn't build a lift.

## 1.2.4

### Fixed
- A belt across a cliff taller than the tallest conveyor lift got no lift and was left too
  steep. The lift now stands raised, its top level with the cliff top, and the belt on the low
  side ramps up to it.
- A belt coming down from a raised lift or pole no longer kinks where it meets the connector. It
  now eases away from the connector's direction before descending.
- With a belt that needed an automatic lift, clicking on an existing support or merger did nothing,
  even though the belt showed as valid. It now builds and connects.
- A belt passing close to a rock wall treated the top of that rock as ground, so it tried to climb
  over the cliff with a huge lift and got rejected, most often when ending on a support on a ledge.
  Rock beside the belt no longer lifts it when the belt's own line is clear.
- A lift on sloping ground stood too far below a raised support or merger for the belt to reach it.
  The lift now stands high enough for the belt to reach the end.

## 1.2.3

### Fixed
- Under a rock arch, cave roof or other overhang, Follow Terrain always went over the top, with
  automatic lifts up and back down, even when both ends were on the open ground underneath. Now
  each overhang is passed under, with any lifts at either end of it, unless going over climbs
  clearly less. Passing under needs at least 4 m of open space, and a belt placed along the top
  of an arch stays on top.
- A short belt between two machine ports bent down towards uneven ground with Follow Terrain on.
  A belt that already runs clear of the ground, at most about 2 m above it, now keeps vanilla's
  straight shape.
- A belt dragged from the ground onto a rounded top, such as a rock arch, got no automatic lift
  and was left too steep. Where the belt can't keep its full clearance over a crest, it now runs
  a little closer to the ground instead of being rejected.

## 1.2.2

### Fixed
- A pipe ending in a vertical riser (for example Straight mode into a floor hole) could get a
  wide, bulging elbow with Follow Terrain on. It now keeps vanilla's tight bend when the terrain
  shape doesn't fit.
- A pipe with no ground under it (over a gap or between floors) came out wavier and higher than
  vanilla's with Follow Terrain on. With nothing to follow, it now keeps vanilla's shape.
- Belts and pipes running alongside a foundation wall were lifted as if the foundation's top were
  ground under them, turning the curve into a stiff climb.
- "Surface is too uneven" could still show on pipes and their supports with Allow uneven surfaces
  on, when the game raised it outside the placement check the mod filtered.
- With Follow Terrain on, a pipe whose route clipped a foundation (for example running from the
  top of a foundation down its side) was blocked with "Surface is too uneven". Vanilla allows it
  with a clearance warning, and now so does the mod. Pipes running into terrain are still blocked.

## 1.2.1

### Fixed
- Lifts placed automatically on steep ground were removed right after building when Construction
  Preferences is installed with its conveyor pole type set to none. It deleted every part built
  alongside a belt, taking them all for poles. The belt pieces stayed, but the lifts were gone.

## 1.2.0

### Changed
- **Allow uneven surfaces is now on by default.**

### Added
- Mod icon, shown in the in-game mod list.

### Fixed
- Fixed a possible memory overrun when filling the build gun key hint bar (Follow Terrain: On/Off row).

## 1.1.0

### Changed
- **Follow Terrain is now a toggle, not a build mode.** Press **Alt + T** while placing a belt, pipe,
  hypertube or railway track to switch it on or off. The old *Follow Terrain* entry in the build mode
  cycle is gone.
- While the toggle is on, the *Default*, *Straight* and *Curve* build modes follow the ground. The route
  keeps the shape that mode gives it from above (a straight belt stays straight) and only the height changes.
- Pipe shape modes (*Noodle*, *2D*, *Horizontal to Vertical*) stay vanilla.
- Railway tracks have no build modes, so for them the toggle applies to every placement.
- The toggle stays on between placements until you press the key again or restart the game.

### Added
- Rebindable key: **Options > Controls > Follow Terrain**.
- Build gun key hint bar shows *Follow Terrain: On* or *Off* (with its key) while placing a supported
  piece, so the state is visible even on flat ground.
- Placement settings, and terrain route fixes (from the earlier commits in this release).

### Technical
- The mod now ships content (input action and mapping context in `Content/Input`), so
  `CanContainContent` is `true`.
- New module dependencies: InputCore, EnhancedInput, UMG, Slate, SlateCore.
- Removed `TerrainBeltsBuildMode.h`.
- Added `Tools/create_input_assets.py` to generate the input assets.

## 1.0.0
- Initial release: Follow Terrain build mode for belts, pipes and tracks, with longer maximum lengths.
