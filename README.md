# Settings Menu

Adds a page "App Recipes" to the F10 menu of [SleekConfig](https://github.com/pedrolecio/SleekConfig), where you can change the settings of my add-ons while you play. Changes apply at once and are saved.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [SleekConfig](https://github.com/pedrolecio/SleekConfig) 1.1.0. To build the add-on, copy the file `sleekconfig.h` from [SleekConfig](https://github.com/pedrolecio/SleekConfig) next to `settings_menu.c`, because it is not in this repository.
- At least one of the mods from the list under [Settings](#settings).
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

This add-on is only useful together with the mods from the list under [Settings](#settings), because the page shows their settings. The settings of a mod that is not installed are left out.

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.Menu.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Settings Menu`, and copy `AppRecipes.Menu.asi` and `AppRecipes.Menu.ini` into it.
4. Start the game. Then open `AppRecipes.Menu.log`, which is in the same folder. A line such as `1.6.0 on: 12 settings on the page.` means that the add-on works. Press F10 in the game to open the menu.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## Settings

The page contains settings for:

- [HDR Output](https://github.com/Jorl17/gtasa-hdr-output): the mode, the brightness of white and of highlights, and the saturation.
- [Lock-On Aim](https://github.com/Jorl17/gtasa-lock-on-aim): the speed of the aim and the crosshair.
- [Weapon Reach](https://github.com/Jorl17/gtasa-weapon-reach): on or off, and the speed.
- [Movement Speed](https://github.com/Jorl17/gtasa-movement-speed): the speed and longer steps.
- [Deformation Guard](https://github.com/Jorl17/gtasa-deformation-guard): the smallest size of a dented car.
- [Building Marks](https://github.com/Jorl17/gtasa-building-marks) and [Christmas](https://github.com/Jorl17/gtasa-christmas): on or off, and the strength of the marks.
- [Weapons on Straps](https://libertycity.net/files/gta-san-andreas/250956-weapons-on-straps-and-in-holster-on-cj.html): whether CJ shows the weapons that he carries.
- [Dynamic Locomotion](https://www.patreon.com/c/MrRealistic): how quickly CJ changes his speed and direction.
- [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395) and [BulletWorks](https://libertycity.net/files/gta-san-andreas/246194-bulletworks-shooting-enhancements.html), when both are installed: whose bullets you use.
- The page also shows the key of [Freeze Frame](https://github.com/Jorl17/gtasa-freeze-frame).
- The page can also have two settings for "Retry Mission", an add-on that is not part of this set.

`AppRecipes.Menu.ini` contains only the choice of bullets, `Mode`: 0 is [BulletWorks](https://libertycity.net/files/gta-san-andreas/246194-bulletworks-shooting-enhancements.html), 1 is [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395), and 2 is both.

## How it works

**One copy of each setting.** Each setting stays in the settings file of its own add-on. When you change one on the page, we write it to that file and call the function `AppRecipes_ReadSettings` of the add-on, which reads the file again. When a file changes in another way, for example with the saturation key of [HDR Output](https://github.com/Jorl17/gtasa-hdr-output), the page shows the new value. [SleekConfig](https://github.com/pedrolecio/SleekConfig) can save the page in a file of its own too, and we ignore the values from there.

**[Weapons on Straps](https://libertycity.net/files/gta-san-andreas/250956-weapons-on-straps-and-in-holster-on-cj.html)** does not have this function, but it reads its settings again within a second after a change.

**Bullets.** We apply this choice by changing one byte in [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395) and one in [BulletWorks](https://libertycity.net/files/gta-san-andreas/246194-bulletworks-shooting-enhancements.html), in memory. The setting appears only when both are the builds that we know.

**[Dynamic Locomotion](https://www.patreon.com/c/MrRealistic)** reads its settings only when the game starts. We also write each new value into its memory and call its own function that applies the settings. We do this only in the build that we know.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |

### Offsets in other mods

The offsets count from the start of the loaded file:

| Address | Name in the source | What it is |
|---|---|---|
| `0x1420` | `APPLY_MOVEMENT` | DynamicLocomotion.asi of 4 December 2026: ApplyCharacterSettings |
| `0xFC2EC` | `find_bullets` | BulletWorks.asi: whether chips and dust appear where a bullet hits |
| `0x3B23C0` | `find_bullets` | JoltPhysics.SA.asi of 26 October 2026: whether [Jolt Physics](https://www.patreon.com/MrRealistic/posts/gta-trilogy-jolt-173433395) simulates bullets |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

`build.sh` builds only the add-on, and needs `sleekconfig.h`, see above.

`test_settings_menu.c` cannot run from this repository alone. It needs a folder with the following files, which are not here:

- `SleekConfig.asi`, a DLL that you build from the settings code of [SleekConfig](https://github.com/pedrolecio/SleekConfig) and that exports a function `Tick`,
- your own `DynamicLocomotion.asi`,
- small DLLs with the names of the plugins on the page, with copies of their settings files.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
