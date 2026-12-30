# Chronicon Community Mods

[**Download v1.1 Beta**](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.1-beta/Chronicon-Community-Mods-1.1-beta.zip) · [Release notes](https://github.com/Mojecy/Chronicon-Community-Mods/releases/tag/v1.1-beta) · [简体中文](../README.md) · [Report an issue](https://github.com/Mojecy/Chronicon-Community-Mods/issues)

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

## Restore and report issues

Exit the game and click **Restore original** before uninstalling or updating the game. Preserve `ChroniconModBackup-27687625` in the game directory. The installer leaves save files alone.

[Report issues](https://github.com/Mojecy/Chronicon-Community-Mods/issues/new) with the game build, GPU, display settings and steps to reproduce. For motion issues, include a few relevant lines from `Motion.log`. Keep personal information, game files, backups and saves private.

The repository contains installer and renderer sources, tests and prebuilt deltas. The complete UI and font authoring pipeline is not included.

[Full instructions](../README-en.txt) · [Build](../BUILD.md) · [Tests](../TESTS.md) · [Font notices](../FONT-NOTICES.txt)
