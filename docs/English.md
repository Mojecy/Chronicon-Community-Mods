# Chronicon Community Mods

[**Download v1.2.2 RC1**](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.2.2-rc1/Chronicon-Community-Mods-1.2.2-rc1.zip) · [4K screenshots](#4k-screenshots) · [Release notes](https://github.com/Mojecy/Chronicon-Community-Mods/releases/tag/v1.2.2-rc1) · [简体中文](../README.md) · [Report an issue](https://github.com/Mojecy/Chronicon-Community-Mods/issues)

Choose high refresh rate, Simplified Chinese UI and combat effect dimming independently. This unofficial release candidate requires [Chronicon on Steam](https://store.steampowered.com/app/375480/) for **Windows x64, version 1.63.2, build 27687625**.

## What's new in v1.2.2 RC1

High refresh rate now keeps the character in sync with camera movement in areas with heat distortion. The fix resolved movement blur in an in-game retest with the heat effect enabled. Game logic still runs at 60 Hz.

Upgrading from 1.2.1? Keep the original backups, leave the detected components and dimming levels selected, and click **Apply changes**. You can skip this release if you do not use high refresh rate.

![Installer showing Player 50% and Summons 25%](installer-en.png)

## Install

1. Close the game and wait for Steam to finish updating. Download the [player ZIP](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.2.2-rc1/Chronicon-Community-Mods-1.2.2-rc1.zip). The installer is unsigned. Compare the archive with the [published SHA-256](release-sha256.txt) before running it.
2. Extract the archive and run `ChroniconMods.exe`. Check the detected game folder. If necessary, select the folder containing `Chronicon.exe` and `data.win`.
3. Choose your components and select **Apply changes**. Users of community versions 1.0, 1.1, 1.2 and 1.2.1 can keep their original backups and current selections. Wait for verification, then launch from Steam. Restore the originals first if another mod edits the same files.

## Combat effects

Try **Player 100% / Summons 25%** to keep your shots while reducing drone flashes. Try **50% / 25%** to dim both. The percentages scale opacity on supported layers. Set both to 100% to disable dimming.

This experimental feature targets identifiable friendly projectiles, firing effects, explosions and lights. It leaves enemy warnings and unknown sources alone. Some drone barrels share a layer with muzzle flashes. In-game coverage is still under test. Disable dimming and report any changes to enemy warnings.

The optional **Comfort preset** changes global flash, shake, bloom and heat effects. Leave it off for selective dimming alone.

## High refresh rate

Use a **120–240 Hz** display mode with **VSync enabled** and a single viewport. This requires Direct3D 11 feature level 11.0. The renderer interpolates camera movement, supported characters and world labels between 60 game updates per second. Sprite animations retain their original poses. Loss of focus, split screen, disabled VSync and unsupported refresh rates return to native presentation.

**240 Hz is experimental.** Offscreen 4K tests in v1.2.1 checked actor and speech alignment at 120, 144, 160, 165 and 240 Hz. Other display configurations and busy combat still need in-game verification. [Test details](../TESTS.md)

## Simplified Chinese UI

For other game languages, select High refresh rate alone. For Simplified Chinese, set **HUD Max Scale**, **Inventory Max Scale** and **Misc. Text Scale** to **4× each**. Lower values stay manual. Tooltip/Card Max Scale is independent.

| Resolution | Panel scale | Target body text | Quest tracker |
| --- | ---: | ---: | ---: |
| 1920 × 1080 | 2.25× | 18 px | 360 px |
| 2560 × 1440 | 3× | 24 px | 480 px |
| 3840 × 2160 | 4.5× | 36 px | 720 px |

Other resolutions retain native layout scaling. This mod also uses borderless fullscreen to reduce window resizing when an IME opens.

## 4K screenshots

These v1.1 screenshots illustrate the Chinese UI. The original is on the left and the modded game is on the right. Select any image to view the **3840 × 2160** original.

### Main menu

Compare the mixed Chinese and Latin text in the first button, the longer multiplayer label and the version number below the FPS counter.

| Original | Mods enabled |
| :---: | :---: |
| [![Main menu · Original](screenshots/menu-original.png)](screenshots/menu-original.png) | [![Main menu · Mods enabled](screenshots/menu-mod.png)](screenshots/menu-mod.png) |

### Town

Compare the names and roles above the vendors, the health and hotkey labels at bottom left, and the wider quest tracker at top right.

| Original | Mods enabled |
| :---: | :---: |
| [![Town · Original](screenshots/town-original.png)](screenshots/town-original.png) | [![Town · Mods enabled](screenshots/town-mod.png)](screenshots/town-mod.png) |

### Combat

Both shots are from the Upper Temple Halls. Compare damage numbers above the enemies, the blue +16 above the player and the quest text.

| Original | Mods enabled |
| :---: | :---: |
| [![Combat · Original](screenshots/combat-original.png)](screenshots/combat-original.png) | [![Combat · Mods enabled](screenshots/combat-mod.png)](screenshots/combat-mod.png) |

### Loading screen

Compare the save check and autosave warning in the center, then look at the controller and keyboard prompts along the bottom.

| Original | Mods enabled |
| :---: | :---: |
| [![Loading screen · Original](screenshots/loading-original.png)](screenshots/loading-original.png) | [![Loading screen · Mods enabled](screenshots/loading-mod.png)](screenshots/loading-mod.png) |

### Area entrance

The entrance view with the mods enabled shows the area title, guard labels, quest objectives and skill hotkeys together.

[![Area entrance with the mods enabled](screenshots/entrance-mod.png)](screenshots/entrance-mod.png)

> Town and combat pairs show different moments in the same areas. The 60 and 160 FPS counters are instantaneous readings. Performance varies by hardware and scene.

## Restore and report issues

Exit the game and click **Restore original** before uninstalling or updating the game. Preserve `ChroniconModBackup-27687625` in the game directory. The installer leaves save files alone. If you enabled the comfort preset, select **Undo preset** separately.

[Report issues](https://github.com/Mojecy/Chronicon-Community-Mods/issues/new) with the game build, GPU, display settings and steps to reproduce. For motion issues, include a few relevant lines from `Motion.log`. Keep personal information, game files, backups and saves private.

The repository contains installer and renderer sources, tests and prebuilt deltas. The complete UI and font authoring pipeline is not included.

[Full instructions](../README-en.txt) · [Build](../BUILD.md) · [Tests](../TESTS.md) · [Font notices](../FONT-NOTICES.txt)
