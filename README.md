# Qt simple shooter game

A top-down 2D shooter written in C++17 with Qt Widgets. You fight one AI bot on a city map, in rounds of 1, 3 or 5 minutes; whoever has more kills when the time runs out wins.

![The player (blue) firing at the bot (green) inside its view cone; the red arc by the player points to where the bot last fired from](docs/screenshot.png)

## Features

- **Limited view:** you only see a 30° cone in the direction you aim (fading out over another 10° on each side) and a small circle around you. Buildings cast shadows, so anyone behind a wall stays hidden.
- **Shot marker:** a red arc around your hero points to where an enemy just fired from (or where its grenade went off), hit or miss, so you can react to shots from the dark. Closer shots give a thicker arc.
- **Weapons:** pistol, automatic rifle, shotgun and sniper rifle, each with its own magazine and reserve, plus grenades. Through the sniper's scope you stand still and, holding Shift, move your view with the mouse past the screen's edge; it stops where you would be looking behind a building. Hold Q longer to throw further. Grenades fly in an arc, bounce off walls, chests and heroes, and explode after 5 seconds.
- **Echoes:** press F to call up an echo of yourself where you were 5 seconds ago. It repeats everything you did since, footsteps and (harmless) shots included, and to an enemy it looks just like you. Press F again before it runs out to take its place. One hit shatters it, and it takes 12 seconds to charge again. The bot has one too, so what you see or hear may not be the bot.
- **Houses:** six buildings you can walk into, with doors you open and close (E) and windows you can see and shoot through but not climb through. They have no roof, so a high grenade can be thrown in over the walls.
- **Hearing:** footsteps, shots and explosions you can't see show up as ripples roughly where they came from, fainter further away and muffled by walls. Hold Ctrl to sneak: half speed, no footsteps. The bot hears you too and comes to check.
- **Hit feedback:** the screen's edges flash red when you're hit; a white × marks where your shots land (a big red one for a kill), and the top of the screen says who killed whom.
- **Chests:** one appears every 30 seconds, sometimes indoors, with ammo, health, armour or grenades inside.
- **The bot** sees exactly what you would in its place. It fights you (with the sniper rifle's scope when you are far away), hides while reloading, searches the spot where it last saw you (scanning through the scope), throws grenades around corners and dodges the grenades it sees.
- **Window size:** maximized by default, one of the common sizes (1280×720, 1366×768, 1600×900, 1920×1080) in Options, or fullscreen (F11). The game zooms to fit and always shows the same part of the map, so a big screen gives no advantage.
- **Bot difficulty:** Easy, Normal (the default) or Hard. An easier bot takes longer to react when it sees you, aims less precisely and throws grenades less often; Hard reacts at once and aims dead on.
- **Rounds, pause and menu:** Esc pauses the game. Going back to the menu keeps the game frozen, so you can continue it later. The round length (1, 3 or 5 minutes) and the bot's difficulty are set in Options.

## Controls

| Key | Action |
|---|---|
| W A S D | Move |
| Mouse | Aim |
| Left mouse button | Shoot (hold for automatic fire) |
| R | Reload |
| Q | Throw a grenade (hold to throw further) |
| E | Open a chest next to you, or open/close a door |
| 1 / 2 / 3 / 4 | Pistol / rifle / shotgun / sniper rifle |
| Right mouse button | Sniper rifle: look through the scope (again to stop) |
| Shift (hold, in the scope) | Move the view with the mouse |
| F | Call up your echo; again to take its place |
| Ctrl (hold) | Sneak |
| X (hold) | Leaderboard |
| F11 | Fullscreen |
| Esc | Pause |

## Building

You need Qt 5.15 or Qt 6 (the Widgets module), qmake and a C++17 compiler. On Debian or Ubuntu, Qt 5 comes with `sudo apt install qtbase5-dev qt5-qmake g++ make`.

Build outside the source folder and run:

```bash
mkdir -p build && cd build
qmake ../shooter.pro
make -j
./shooter
```

To use Qt 6, run the `qmake` from your Qt 6 installation instead, for example `~/Qt/6.11.2/gcc_64/bin/qmake ../shooter.pro`. You can also open `shooter.pro` in Qt Creator.

## Tests

The `tests/` folder has a Qt Test suite covering pathfinding, weapons, the field of view, the bot, the shot marker, pausing, the menus and rounds. It runs without a display and takes about a minute, since many tests play out in real time:

```bash
mkdir -p build/tests && cd build/tests
qmake ../../tests/tests.pro
make -j
make check
```

To also check for memory errors and leaks, build the tests with AddressSanitizer:

```bash
mkdir -p build/tests-asan && cd build/tests-asan
qmake ../../tests/tests.pro CONFIG+=debug "QMAKE_CXXFLAGS+=-fsanitize=address -fno-omit-frame-pointer" "QMAKE_LFLAGS+=-fsanitize=address"
make -j
LSAN_OPTIONS=suppressions=../../tests/lsan.supp ./tests
```

## Project layout

| Folder | Contents |
|---|---|
| `core/` | Constants, the game clock (game time that stops while paused) and saved settings |
| `ui/` | Windows, menus, the bottom bar and the overlays |
| `world/` | The map and its houses, the view, the field of view, the shot marker and the objects on the map |
| `characters/` | The player, the bot and its pathfinding, kill/death stats |
| `weapons/` | Guns, bullets and grenades |
| `tests/` | The test suite |

`shooter.pro` builds the game; the list of game sources lives in `game.pri`, which the tests share.
