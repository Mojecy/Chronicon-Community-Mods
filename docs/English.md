# Chronicon Community Mods

[**Download v1.2.3 RC4**](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.2.3-rc4/Chronicon-Community-Mods-1.2.3-rc4.zip) · [4K screenshots](#4k-screenshots) · [Release notes](https://github.com/Mojecy/Chronicon-Community-Mods/releases/tag/v1.2.3-rc4) · [简体中文](../README.md) · [Report an issue](https://github.com/Mojecy/Chronicon-Community-Mods/issues)

Choose high refresh rate, Simplified Chinese UI and combat effect dimming independently. This unofficial release candidate requires [Chronicon on Steam](https://store.steampowered.com/app/375480/) for **Windows x64, version 1.63.2, build 27687625**.

## v1.2.3 RC4 test build · Hellfire

RC4 dims fireballs, trails, lights and impact flashes from the Hellfire enchantment using the Player setting. Verified summon casts follow Summons.

Try **Player 10%** and leave Summons unchanged. At 10% and 25%, the game draws fewer overlapping fireballs and impact flashes in each small area. Select 50% or higher to keep every trajectory. Hostile and unidentified effects keep their original settings. [Offline checks](../TESTS.md) cover mixed casts. In-game frame rates still need testing.

To upgrade from RC3 with the RC4 test package, close the game, keep the original backup, open the new installer and confirm the settings before selecting **Apply changes**.

## v1.2.3 RC3 fixes clipped quest titles

Upgrading from RC2 to RC3 changes game files only when the Simplified Chinese UI is enabled.

After the sailing quest, the tracker could cut off the title of “又回来了” when the current step had no objective text. RC3 reserves space for the full title even when it appears alone. Quest progress stays the same.

The [offline checks](../TESTS.md) covered 105 titles and 199 objectives, including five blank entries. The fix still needs confirmation in a live playthrough.

![Installer showing Player 10% and Summons 100%](installer-en.png)

## Install

1. Close the game and wait for Steam to finish updating. Download the [player ZIP](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.2.3-rc4/Chronicon-Community-Mods-1.2.3-rc4.zip). The installer is unsigned. Compare the archive with the [published SHA-256](release-sha256.txt) before running it.
2. Extract the archive and run `ChroniconMods.exe`. Check the detected game folder. If necessary, select the folder containing `Chronicon.exe` and `data.win`.
3. Choose your components and select **Apply changes**. Users of community versions 1.0 through 1.2.3 RC3 can keep their original backups and current selections. Wait for verification, then launch from Steam. Restore the originals first if another mod edits the same files.

## Combat effects

**Playing a Templar? Try Player 10%, then 25% on the same map.** Keep Summons at your usual level and leave the Comfort preset off for both runs. In a pack of enemies, can you see ground warnings through repeated novas? Can you still follow the hammers?

- The 10% setting is available for both Player and Summons. Dimming covers more holy bolts, hammer trails, holy novas, Expulsion and Judgment bursts. RC2 fixes intermittent flashes at full brightness in both Expulsion rings.
- Dimming also covers selected effects, including firestorms, axe novas and laser drone shots. [Effect coverage](../FX-COVERAGE.md)
- All 64 Expulsion cases passed [RC2 offline testing](https://github.com/Mojecy/Chronicon-Community-Mods/blob/v1.2.3-rc2/TESTS.md). The 18 enemy, warning and shared functions checked matched the original byte for byte. We still need in-game feedback on how overlapping effects and bloom affect visibility.

Player and Summons each offer **10%, 25%, 50%, 75% and 100%**. Lower values dim more. Try **Player 100% / Summons 25%** to keep your shots visible while reducing drone flashes. Set both to 100% to disable dimming.

The selected level scales sprite opacity or additive particle color on supported friendly effects. Spell lights retain some ground illumination. Multiple effects can still add up in a crowd. Some drone barrels share a layer with muzzle flashes and will dim together.

Enemy warnings and unknown sources retain their original settings. **If enemy warnings or projectiles look dimmer**, disable combat effects dimming, click **Apply changes**, then [report the map, enemy, skills, both levels and Comfort preset status](https://github.com/Mojecy/Chronicon-Community-Mods/issues/new).

The optional **Comfort preset** changes global flash, shake, bloom and heat effects. Leave it off for selective dimming alone.

## High refresh rate

RC4 keeps the v1.2.2 RC1 fix for character ghosting in areas with heat distortion. The earlier in-game retest confirmed the fix with heat distortion enabled.

Use a **120–240 Hz** display mode with **VSync enabled** and a single viewport. This requires Direct3D 11 feature level 11.0. The renderer interpolates camera movement, supported characters and world labels between 60 game updates per second. Sprite animations retain their original poses. Loss of focus, split screen, disabled VSync and unsupported refresh rates return to native presentation.

**240 Hz is experimental.** Offscreen 4K tests in v1.2.1 checked actor and speech alignment at 120, 144, 160, 165 and 240 Hz. Other display configurations and busy combat still need in-game verification.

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

[RC4 developer kit](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.2.3-rc4/Chronicon-Community-DevKit-1.2.3-rc4.zip) · [Full instructions](../README-en.txt) · [Build](../BUILD.md) · [Tests](../TESTS.md) · [Font notices](../FONT-NOTICES.txt)
