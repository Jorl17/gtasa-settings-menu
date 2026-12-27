# Settings Menu

A page in the F10 menu of [SleekConfig](https://github.com/pedrolecio/SleekConfig) with the settings of our add-ons.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [SleekConfig](https://github.com/pedrolecio/SleekConfig) 1.1.0. Its header `sleekconfig.h` comes with it and is not in this repository. Put it next to `settings_menu.c` to build.
- Each add-on whose settings should be on the page.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file and the `.ini` file into a new folder in `modloader`, for example `modloader/Settings Menu/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the files again.

It is only useful together with our other add-ons, because its page shows their settings.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.Menu.asi 1.6.0: an "App Recipes" page in the SleekConfig menu (F10) of GTA San Andreas 1.0 US.

Each setting on the page is stored in the ini file of the plugin it belongs to, and that file is the only copy we use.
When the player changes a setting, we write it to the ini and call AppRecipes_ReadSettings in that plugin. When an ini
changes in another way, for example with the saturation key of HDR Output, we show the new value on the page.
[Weapons on Straps](https://libertycity.net/files/gta-san-andreas/250956-weapons-on-straps-and-in-holster-on-cj.html) has no AppRecipes_ReadSettings, but it reads its ini again within a second of a change.
SleekConfig can also save the page in a file of its own. We ignore the values it loads from that file at the start.

The choice of bullets is in AppRecipes.Menu.ini. We apply it by writing one byte in [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395) and one in [BulletWorks](https://libertycity.net/files/gta-san-andreas/246194-bulletworks-shooting-enhancements.html),
and only when both are the builds we know.

[Dynamic Locomotion](https://www.patreon.com/c/MrRealistic) reads its ini only when the game starts. We write each new value into its settings in memory too, and
call the function in it that copies them to the running animation. We do this only in the build we know.

AppRecipes.Menu.log, next to the .asi, contains the settings we added and each change.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |

## Settings

`AppRecipes.Menu.ini` has the settings, each with an explanation.

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_settings_menu.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
