# Chronicon Community Mods

[**Download v1.1 Beta**](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.1-beta/Chronicon-Community-Mods-1.1-beta.zip) · [4K screenshots](#4k-screenshots) · [Release notes](https://github.com/Mojecy/Chronicon-Community-Mods/releases/tag/v1.1-beta) · [简体中文](../README.md) · [Report an issue](https://github.com/Mojecy/Chronicon-Community-Mods/issues)

Two optional mods for [Chronicon on Steam](https://store.steampowered.com/app/375480/Chronicon/). This unofficial beta requires **Windows x64, version 1.63.2, build 27687625**. You need your own copy of the game.

![Bilingual installer with individual toggles for both mods](installer-en.png)

## Install

1. Close the game and wait for Steam to finish updating. Download the [player ZIP](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.1-beta/Chronicon-Community-Mods-1.1-beta.zip). The installer is unsigned. Compare the archive with the [published SHA-256](release-sha256.txt) before running it.
2. Extract the archive and run `ChroniconMods.exe`. Check the detected game folder. If necessary, select the folder containing `Chronicon.exe` and `data.win`.
3. Select either or both mods and choose **Apply changes**. Wait for verification, then launch from Steam. Keep the original backups when upgrading from community 1.0 Beta. Restore original files first if you use another patch that changes the same files.

## High refresh rate

Use a **120–240 Hz** display mode with **VSync enabled** and a single viewport. This requires Direct3D 11 feature level 11.0. The renderer interpolates camera movement, supported characters and world labels between 60 game updates per second. Sprite animations retain their original poses. Loss of focus, split screen, disabled VSync and unsupported refresh rates return to native presentation.

**240 Hz is experimental.** Two synthetic 4K runs averaged 240.01 and 239.99 offscreen submissions per second. Submission intervals reached 11.356 ms under load. Physical 240 Hz output still needs testing. CPU usage can increase above 180 Hz. Try 144 or 165 Hz if needed.

## Simplified Chinese UI

For other game languages, select High refresh rate alone. For Simplified Chinese, set **HUD Max Scale**, **Inventory Max Scale** and **Misc. Text Scale** to **4× each**. Lower values stay manual. Tooltip/Card Max Scale is independent.

| Resolution | Panel scale | Target body text | Quest tracker |
| --- | ---: | ---: | ---: |
| 1920 × 1080 | 2.25× | 18 px | 360 px |
| 2560 × 1440 | 3× | 24 px | 480 px |
| 3840 × 2160 | 4.5× | 36 px | 720 px |

Other resolutions retain native layout scaling. This mod also uses borderless fullscreen to reduce window resizing when an IME opens.

## 4K screenshots

The original is on the left and the modded game is on the right. Select any image to view the **3840 × 2160** original.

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

Exit the game and click **Restore original** before uninstalling or updating the game. Preserve `ChroniconModBackup-27687625` in the game directory. The installer leaves save files alone.

[Report issues](https://github.com/Mojecy/Chronicon-Community-Mods/issues/new) with the game build, GPU, display settings and steps to reproduce. For motion issues, include a few relevant lines from `Motion.log`. Keep personal information, game files, backups and saves private.

The repository contains installer and renderer sources, tests and prebuilt deltas. The complete UI and font authoring pipeline is not included.

[Full instructions](../README-en.txt) · [Build](../BUILD.md) · [Tests](../TESTS.md) · [Font notices](../FONT-NOTICES.txt)
