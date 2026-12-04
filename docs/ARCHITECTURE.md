# Architecture

How the port is built: the layers, the rules between them, and why the game runs in an emulator core, SameBoy or mGBA's Game Boy core, each with one small patch. The facts of the game's engine that the host relies on are in [`GAME_HOOKS.md`](GAME_HOOKS.md), the formats of its data in [`ROM_DATA_FORMATS.md`](ROM_DATA_FORMATS.md).

## The SameBoy strategy

The game runs unmodified in SameBoy, an emulator that aims at accuracy first. Its one patch changes only how the sound channels are mixed into the output, never the game's state ([`third_party/sameboy/VERSION.md`](../third_party/sameboy/VERSION.md)). The Faithful profile on it is therefore exact by construction: it is the game, frame for frame, on the player's own ROM. The player may choose mGBA's Game Boy core instead (Display › Advanced › Core, Fast), several times lighter, for small devices: every layer below runs on both cores through the same interface, SameBoy staying the reference, and the routes hold on both. Everything the port adds, the widescreen view, the camera, the options, the mods, is a host around that core that **observes** the game's state and presents it, instead of reimplementing the game's logic.

The project's first chain took the other road: a static recompilation of the ROM into C. Such a chain needs a generation step per ROM, and to be correct it must reproduce the machine's timing anyway. The game's vblank handler works to a budget of cycles and its LCD interrupts fire per line: moving an interrupt by a few cycles changes what the handler finishes, and an interrupt that lands inside a replaced routine pushes different bytes on the stack. The recompiled code ends up as an unrolled interpreter around a complete emulator, with the same observables as an emulator and more moving parts: generation, patches, private build identities. With an accuracy-first core those observables come for free, and replacing a routine by native code is neither needed nor, for whole subsystems, even possible cycle for cycle: what the port keeps equal is the observable state of each frame.

The consequence that matters most for a contributor: nothing is generated per ROM. A fan game, a BPS patch of an original, runs as soon as the port knows where its engine keeps the variables the host reads, which is a compatibility profile of addresses (see "Fan games" below). That is why the Enhanced view costs almost nothing on a fan game: the game still draws, loads and routes its rooms itself; the host only needs to know where to look.

The ghost instance follows from the same choice. The Enhanced view shows the neighbouring rooms, and a room's terrain depends on the game's substitutions (flags, seasons, the room's own code; `ROM_DATA_FORMATS.md`, section 2.4). Those are never reimplemented: a second instance of the core, loaded from a savestate of the live one, lets the game itself load the neighbour by its own scrolling transition, and the host reads the result.

## Layers

```text
the player's ROM (+ a fan game's BPS patch, + the mods' houses composed in memory)
        |
        v
SameBoy core, vendored, one output patch    <- runs the game; the only authority on gameplay
  (or mGBA's Game Boy core, one patch)       <- the same, lighter, when the player chooses Fast
        |            |               |
   framebuffer   direct access    callbacks (vblank, memory write, execution)
        |            |               |
        |     guest bus (bank + offset), entry and return hooks, register journal
        |            |
        |     differential harness: recorded routes, live-state fingerprints
        |            |
        v            v
native host
   Faithful: shows the core's framebuffer
   Enhanced: software PPU from the state committed at vblank, neighbours from a ghost instance,
             smooth camera, status bar placed in a wide band
   gameplay options: continuous transitions, item hotkeys, the swim's hold, the cheats (closed transactions of the bus)
   mods: Lua run during the game, acting through the game's own routines
        |
        v
host facade (window, input, audio, files) -> SDL 3; launcher

engine/game/data: readers of the ROM's data (rooms, tilesets, graphics), for the ghost's classification
                  of rooms and the mods' composition
```

The tree:

| Directory | What it holds |
| --- | --- |
| `engine/core`, `engine/rom` | the core's interface (`core.h`: memory, registers, hooks), its SameBoy and mGBA implementations (`core_sameboy.c`, `core_mgba.c`, the only files that see each core), the free boot ROM and composite savestates; the ROM loader (a zipped file's inside, `zip.c`), SHA-1 identification and BPS patches |
| `engine/game/guest` | the guest bus, the hooks, the register journal, the transactions, the fingerprints, the tables generated per game |
| `engine/game/profiles` | the profiles of the recognised images, and each fan game's manifest and generated table |
| `engine/game/data` | the ROM data readers and their oracle against the disassembly |
| `engine/render` | the software PPU and its per-class comparison with the core |
| `engine/ghost`, `engine/neighbours` | the ghost instance and its cache key; the objects, sprites and tile animation of a neighbour |
| `engine/enhanced` | the camera, the compositor and the Enhanced view |
| `engine/gameplay` | the continuous transitions (with the prediction of the collisions of the room a scroll enters, from the ROM's tables, while the game loads it) and the item hotkeys, the only code that asks the bus to write |
| `engine/mods` | the Lua runtime, the houses' composition, the mods' storage |
| `engine/language` | the official translations, and the Japanese, Polish, Brazilian Portuguese, Chinese and Korean ones: a source ROM's pack, extracted (the tables of exceptions, the rules that adapt a text to the US code, the port's own texts) and read, and a language composed into the image |
| `engine/session`, `engine/host` | what a session shares between the launcher and the harness (routes, route effects, the hotbar's model, mods and language of a session); the host facade and its backend without a window |
| `launcher`, `android` | the SDL 3 launcher and its drawn interface; the Android application |
| `harness`, `tests`, `tools` | the differential harness; the tests without a ROM; the route suite and the checks |

## Principles

- **The core is the only authority.** The game runs in SameBoy, or in mGBA when the player chooses it; the host reads the game's state and never reimplements its logic. What needs a computation of the game (a neighbour's terrain with its substitutions) is asked of the game itself, in a ghost instance.
- **Faithful depends on the core alone.** The renderer, the hooks and the mods are layers above; the Faithful profile shows the core's framebuffer and stays playable if everything else is absent or off.
- **Reads by physical address, never through the guest CPU's bus.** The host reads the core's memory by bank and offset, through direct access; the CPU bus returns `$ff` on VRAM and OAM while the PPU draws and drops writes.
- **The presentation never writes into the game.** Enhanced never changes the live instance, and the route suite compares the live-state fingerprints with and without the view on every route. The only guest writes are the seven closed transactions of the bus, at the safe points of [`GAME_HOOKS.md`](GAME_HOOKS.md), section 6: the continuous transitions (with `--continuous-swim`, through a swim too), the item hotkeys, the mods' calls to the game's own routines, a language's texts served where the game looks a text up (and, in Chinese and Korean, its characters of two bytes drawn into the game's own text box tiles), the swim's hold, a stroke's test answered as for a press, the cheats, the damage, the ammunition used and the rupees taken answered at the instructions that read them, and the compact text, the text box's lines drawn in the font's own widths (in Enhanced alone).
- **One fact in one place.** An address or a format lives in the reference documents or in code generated from the pinned disassembly (`config/disasm.json`), resolved per game: Ages and Seasons do not share addresses.
- **Every comparison is intra-core.** Same core, same inputs, with and without hooks, with and without Enhanced; the fingerprints exclude the dead stack bytes below each thread's SP and nothing else.
- **Portability by construction.** No SDL, POSIX or system call outside the host facade and the launcher; no Python at run time.

## Dependency rules

```text
Faithful ------> core
Enhanced ------> core (read), bus, hooks, journal, engine/game/data     ; never the other way
mods ----------> the game's routines through the call transaction      ; never a byte of code
harness -------> core, bus, recorded routes                            ; depends on no presentation
ghost ---------> core, bus, engine/game/data (classification of rooms) ; never the live instance
engine/game/data -> ROM                                                ; depends on nothing else
```

## Addresses and hooks

Every address the host reads or hooks comes from tables generated from the symbol files of the [oracles-disasm](https://github.com/Stewmath/oracles-disasm) disassembly, at the commit pinned in `config/disasm.json` (`engine/game/guest/gen_guest_tables.py`, `engine/game/data/gen_tables.py`), never written by hand: `tools/check_guest_addresses.py` refuses a hexadecimal literal in the guest's address space outside the hardware map. The disassembly is the provenance of those names and addresses; no byte of the ROM is in the repository, which the CI audits (`tools/audit_tracked_files.py`). The hooks are entry and return points of the game's functions and memory write callbacks on the core; which ones, what they read, and where a write is safe, is [`GAME_HOOKS.md`](GAME_HOOKS.md).

## The native renderer

`engine/render` is a software CGB PPU: it composes each frame from the state committed at vblank (VRAM, OAM, the PPU's palettes, and LCDC, SCY, SCX, WY, WX per line rebuilt from the journal of register writes), with the selection of ten objects per line, the priority by OAM index, the background/object priority and the window. Each vblank is classified (normal, LCD off, first frame after the LCD comes back, LCD behaviours 0 and 1, 5 and 6, a commit during the scan, no scan) and the native image is compared pixel for pixel with the core's framebuffer; frames committed during the scan are not compared, nor a line whose scroll was written late, while it was drawn (the core mixes both values there; the rest of the frame is compared). The Enhanced view draws the neighbours and the parts of the band outside the core's window with it.

## The ghost instance

`engine/ghost` is a second instance of the core, loaded from an in-memory savestate of the live one, in which the game loads a neighbouring room: the ghost forces the game's scrolling transition (bit 7 of `wScreenTransitionDirection`), runs until `initializeRoom` returns and a frame more, waits for the palette thread to rest, and delivers the committed map, tiles and palettes; Link is not moved. It runs synchronously with a budget of guest frames per call, or in a host thread; it never writes into the live instance. During its run it raises `wDisableWarpTiles` (a warp tile under Link would otherwise replace the forced scroll by a warp) and restores it before keeping its settled state. A live state the game cannot scroll from (a text box, a scene) starts no run: the rooms already drawn stay, and the next ones wait for the game to be back in play. A savestate's load throws them away, so until the band has been filled in play once, a run from the live state closes its text box in the ghost's copy (`oracles_ghost_set_release`). A scene is not let go: it leaves its palettes and tiles in the video, which a scroll into a room of the same tileset does not load again, and the band stays black to its end rather than show rooms in its colours.

Each rendered room is a cache entry that stays valid while the bytes of the cache key its substitutions actually read keep their value (`engine/ghost/ghost_key.c` lists the ranges and the reason for each, and the trace the harness runs refuses any read outside them): a chest opened three rooms away does not drop it; its own flag, or a global flag its tiles depend on, does. The cache is filled ahead, one run at a time, first the rooms the band shows, then those beyond; a room the game routes itself (the Lost Woods, Ages' scrambled forest) is asked of the ghost from the live state, direction by direction. Neighbours come from the map of groups 0 and 1, from the rooms that open onto each other in an interior, and from the floor's layout in a dungeon; the Maku tree's screen stands alone, from the first frame a loaded game or a warp shows it, before normal play. A profile's named rules decide the exceptions (the seasons, Ages' sea, the tileset that places a room on its map).

## The Enhanced compositor

`engine/enhanced` composes the wide surface, the size of the view's level in the screen's shape (`compositor.h`): near 256x144, medium 384x216, far 480x270 (the drawn-back view, `--zoom-out`), or on a 4:3 screen near 213x160, medium 320x240 and far 480x360; far fitted to a screen those fill badly, from a closed list of sizes the view takes (426x320 for 1280x960, 412x360 for 1240x1080; `oracles_enhanced_far_fitting`, one pure function for the launcher and the harness's `--screen`). A band of sixteen lines at the top holds the status bar copied from the core and centred, or with `hud=wide` cut into the game's own blocks and laid out across the band; the world band below it holds the play area placed by a host camera in world coordinates, the neighbours from the ghost's cache around it. The camera is a smooth reducer (dead zone, bounded look-ahead, damping) fed from the guest bus with Link's world position; a second reducer drives the vertical axis. Through a fade at white or black, where nothing of the world shows, both come to rest at once, the follow run on over Link's place until it stops (`oracles_enhanced_camera_settle`), so that the world shows again with the camera where it stays. Large rooms (dungeons) are shown whole, centred; frames outside the world (menus, cutscenes, the file select) show the core's 160x144 image framed, and a room's load the HUD band as in play above the play area alone. Columns no terrain covers yet are black, never a wrong terrain. When the core's image is one colour (a blank between two rooms, the LCD off, a flash), the whole surface takes that colour after everything else is drawn (`oracles_enhanced_compose_void`): the view's mode, its camera and the load go on under it unchanged, so that nothing jumps when the picture comes back.

## The neighbours' objects

What the band shows of a neighbour's objects, at one of two levels (`--enhanced-neighbours off|static`, `static` by default): `off`, the terrain alone; `static`, the objects in the state the game creates them in when Link enters the neighbour by the edge he would cross, captured during the ghost's terrain run and shown at their place. Objects whose state at creation would not be that of the real entry are not shown: those the room's list places at random (their position depends on the RNG and the edge of entry; `GAME_HOOKS.md`, section 4.3) and those another object creates.

**Animated in place.** A shown interaction or part whose animation loops over several poses, and whose own code advances it in the game, goes through that loop where it was captured (`engine/enhanced/view_poses.c`): a villager marks time, a flower or a fountain moves; one the game shows one frame in two flickers so in the neighbour too, taken as drawn from its sprites on the screen in a captured frame (its record is read a frame after the OAM kept). The step is the game's `interactionAnimate` and `partAnimate` on the ROM's tables (`engine/neighbours/object_animation.c`, `GAME_HOOKS.md`, section 4.2), one call at each return of `updateAllObjects` in normal play, the frames the game animates its own on; a pose's sprites are built at the captured place (`oracles_object_sprites_pose`), and the neighbour's OAM is composed again with them, the lines its changed entries cover drawn again under the same budget per frame as the tiles' animation. This is a deliberate exception, for this step alone, to the rule that the game's logic is never reimplemented, as are the tiles' animation and the objects' sprites; the harness proves it against the live game (`--object-animation-check`). Whether the code advances it is the game's own answer, read once per capture: after the settled state is kept, the ghost lets the room's interactions and parts run for two updates of the objects (its enemies frozen, `ORACLES_GHOST_PROBE_UPDATES`), and an object is animated only when each update was one call of the step from the last (`animated_by_code`, `oracles_object_animation_animated`), the first of which may set again the animation it plays, its first entry one of its loop, the probe then asking one update more (`oracles_object_animation_restarted`, `ORACLES_GHOST_PROBE_RESTART_FRAMES`: Subrosia's water carriers choose again on their first update the animation they were created with); the check holds that verdict against the live game's first updates after the scroll and every change the step makes for an animated object against the game's while Link is away. Frozen still, then: every object whose code holds, resets, never advances or otherwise changes its animation in the state captured (Vasu's snakes, Tingle's balloon, a seed shooter, a side-scroll platform, a springbloom flower waiting for Link, an NPC turning), the enemies (their code animates them as they walk; in place they would walk without moving), a fan game's whose tables are not resolved, and every object in the Low quality. When a transition enters a neighbour, its objects go back to their captured pose, the one the game freezes them in during the scroll; the render that shows it takes a place of the frame's budget kept for it, and the other neighbours go on. Nothing is written into the game: the state is the host's.

### Who draws an object during an entry

From the frame the game decides a transition (T1) to the end of the scroll (Tfin), each object drawn has one source per frame:

- inside the core's window, the core draws the live objects; an object of the entered room that is still invisible (before its initialisation) is not there, and the view adds nothing inside the window;
- outside the window, the objects of the room left: its capture for those it shows where the game last drew them; the others (placed at random, created by another object, unpaired, or captured elsewhere) from an image of that room's sprites taken at the frame before the decision, whole until Tfin, then fading out over sixteen frames; the whole image where the room has no capture, or where its capture's objects read the side the room was entered by and it was run from another side than the game entered it by (until Tfin, then while it stays out of date beside the room entered); a large room, whose capture through the scroll is its terrain alone, has its objects kept from the game's drawing on screen as the scroll starts, those beyond the window included, then as the game froze them once its drawing of the scroll is on screen, each taking the game's drawing of it while the game writes all its entries on its LCD, and, while it leaves out some (past its screen), built again in the pose the entries it writes show (one it animates through the scroll keeps one pose across the window's edge, a person of two columns leaving by the side included), with the tiles the game draws them with in its window, whole until Tfin and while its terrain alone stands for it, then, from the first frame its entry stands there, left to it where it shows them or fading out over sixteen frames, as they all do from the first frame nothing shows the room or as the next scroll starts;
- outside the window, the entered room's objects: the capture, for the objects that are paired with a live one, at the live object's position once it has initialised, at the captured position before; nothing for the others; the entry, small or large, draws each paired one in the pose the live object shows on the first frame of the transition it has initialised on (`ev_entry_live_poses`): the game draws the direction of many an enemy at random as it initialises it and holds it until the scroll ends, the ghost having drawn its own from another state of the generator, and a person in its captured pose would change as it crosses into the window; its entries inside the ghost's window are written again for that pose when they are its captured pose's, and a large room's entry, which draws its objects past the ghost's window from their records, builds its sprites there for it, when it stands wholly past that window or its entries there are its captured pose's (the capture's otherwise), an object the neighbour animates in place included; an object the scroll runs (an interaction or a part with bit 7 of its enabled byte set) keeps its capture's pose; the turn its first update after the scroll may make is the game's, as inside the window; a room in view before the game creates its objects shows them in their capture's pose until then, and changes them at once on that frame, the case accepted (`enhanced.large_entry_pose_switches` counts it);
- the only live sprites the view draws past the window's edges are Link and the objects of mode 3; the live OAM entries of objects of modes 1 and 2 that fall outside the left and top edges are ignored, recognised by the tags of the live instance's sprites.

After Tfin the entered room is the active one and entirely in the window: the core draws its objects. The entered room's objects the capture did not show fade in over sixteen frames from the frame they become visible, as the room left's fade out beyond the window.

### Pairing

Between the room's entry and the return of the objects' first update after `initializeRoom` (where an object of the room may create others: Seasons' troupe in 0:98, Nayru and the animals in Ages' 0:39), each instance, live or ghost, numbers the objects created in order, from the creation events of interactions, enemies and parts; each event carries the caller's return address, and allocation failures are counted by type on the same returns. The number is kept per slot with the object's key (type, `id`, `subid`, `var03`) and cleared when the slot is freed. The key is read once, at the return of `initializeRoom` for the objects the initialisation created and at the return of that first update for those created during it, whatever the number of frames the update spans: an object a ghost kept before its key was read (its own code run, the update still going) is paired by the key read since, as the live room's. A key whose `id` is $00 counts as not read yet: an object of id $00 at the return of `initializeRoom` (`INTERAC_GRASSDEBRIS`) has its key read again at the return of that first update. An object created after that first update has no number and is never paired.

For each key, the numbered objects of the two sides are paired in the order of their numbers. If the count of numbered objects of a key differs between the two sides, that key alone is unpaired; if the sequence of keys created before the room's object list (the room's own code, Maple, a remembered companion, the time portal) differs, the whole room is unpaired. The position plays no part. Two creations give the same sequence of keys when they have the same object list, the same flags, the same entry of `wEnemiesKilledList`, the same `wStaticObjects` and the same objects created before the list, and no type ran out of slots.

## Fan games

A fan game is a BPS patch of an original ROM; the player keeps the base ROM and the patch, and the port applies the patch in memory at each launch (`engine/rom/bps.c`) and never writes the image. A recognised fan game is a **compatibility profile** (`engine/game/profiles/profile.c`): its image's SHA-1, its family (Ages' or Seasons' engine), the options it qualifies (continuous transitions, the swim through them, the drawn-back view; the item hotkeys only where its profile qualifies them), and its named rules (the seasons, the Lost Woods' routing, the map by tileset...): the engine asks for a rule, never for a game. Its addresses are a manifest beside its table (`engine/game/profiles/<game>/manifest.json`), reduced to what the generator reads (`engine/game/profiles/gen_tables.py`), from which the checked-in `tables.c` and `identity.h` are generated and checked by the `oracles-fan-game-tables` test. A profile's addresses come from the game's published source or from the hack base it is built on, never from a byte of the patched image in the repository. An image with an Oracle's header but no profile plays in Faithful without hooks; options that need a profile are refused with the reason.

## Mods

A mod is a directory of Lua files run during the game by `engine/mods`: its conversations hold the game's keys and draw over the screen, and it acts on the game through the bus's call transaction, which makes the game run one of its own routines from a closed list. A mod that declares a house has it composed into the image in memory before the core exists, so the core, the ghost and the view all read the same image. [`MODDING.md`](MODDING.md) says how to write one.
