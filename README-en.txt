Chronicon Community Mods  /  1.2.3 RC6
Combat effects  +  High refresh rate  +  Simplified Chinese UI

Changes
  RC6 fixes missing numbers at the right edge of Simplified Chinese
  tooltips. The Infernal Forge sprint blessing now keeps its seven-second
  duration together at the reported width. Stats and timers are unchanged.
  The fix also covers wrapped equipment, buff, skill and codex labels.
  Plunder objectives now measure the same inset used when drawing.
  Keep your original backup and selections. RC5 users without the Chinese
  UI component already have identical game files.

RC5 combat effects
  RC5 covers the Holy Fire aura and periodic particles, Provoke ring and
  tethers, selected friendly ground sparks and associated spell lighting.
  At 10% and 25%, nearby friendly bursts, trails, tethers and spell lights
  dim further in dense groups. Choose 50% or higher for fixed intensity.

  "Dim overlapping enemy ground glow" is independent and off by default.
  It halves only the secondary halo of a later overlapping enemy lava pool
  with a verified active warning. Main sprites and warnings keep their
  original parameters. Other hostile ground effects remain unchanged.

  For a Templar test, start at Player 10%, Summons 25%, ground glow off.
  Compare Provoke and Holy Fire first, then add hammers and Hellfire. Test
  the ground switch separately on overlapping lava. If warning visibility
  changes, disable both dimming controls, apply and report the encounter.
  Live combat visibility and frame times still need player testing.

Previous changes
  RC4 dims Hellfire from equipment using the Player setting. This covers
  falling fireballs, trails, spell lighting and impact flashes. Verified
  summon casts follow Summons. Enemy casts and warnings stay visible.
  At 10% and 25%, overlapping fireballs and flashes in a small area
  share a drawing limit. Select 50% or higher to see every fireball.
  Hits and particle counts stay the same. FPS still needs in-game testing.

  RC3 fixes clipped quests in the Simplified Chinese quest tracker.
  RC2 fixes intermittent full-brightness Expulsion effects in both rings.
  Keep the original backup when upgrading from RC1 through RC5.

  Try Player 10% for a Templar using holy bolts and spinning hammers.
  Use 25% if you prefer a more visible trail. Keep Summons at your usual
  setting and leave the separate comfort preset off when comparing.

  The new controls cover selected holy bolts, hammer trails, holy novas,
  Expulsion and Judgment bursts, including repeated hits in crowds.
  Other classes gain coverage for selected rings, trails, storms and drone
  shots. The 1.2.2 RC1 heat distortion fix stays in place. Use Restore
  original in this installer before switching to an earlier release.

Requirements
  Steam for Windows x64, game version 1.63.2, build 27687625.
  We recommend Windows 10 or 11 with .NET Framework 4.8.
  Both game files must match a known pair. Remove other mods that change
  Chronicon.exe or data.win first. Use the top-right button to switch language.

Installation
  1. Close the game and wait for Steam downloads to finish. If upgrading from
     community 1.0 through 1.2.3 RC5, keep the backups. For other mods, restore the
     original files using the tool that installed it.
  2. Extract the ZIP and open ChroniconMods.exe. Check the detected location.
     If necessary, browse to the folder containing Chronicon.exe and data.win.
  3. Check your selections and click Apply changes when prompted to upgrade.
     Wait for verification to finish and start the
     game from Steam. To change mods later,
     close the game, choose the new combination and apply again.
  4. Click Restore original to uninstall. Restore before a game update, a
     Steam file verification or a switch to another mod where possible.

Combat effects (experimental, designed for solo play)
  Keep any existing mods selected. Enable Combat effects, set Player and
  Summons separately, then click Apply changes. Restart through Steam.
  Each row offers 10%, 25%, 50%, 75% and 100%. Both default to 50% when
  first enabled. To dim only summons try Player 100% and Summons 10% or 25%.
  Use 100% for both to disable friendly dimming. Turn off the separate
  ground glow switch as well to restore all selective effects.
  These levels scale sprite opacity or additive particle RGB. Spell lamps
  start at 28%, 40%, 60%, 80% and 100% of their central RGB, respectively.
  Layers can still overlap. Overall scene brightness will vary.

  All local players share the Player level. Some firing barrels share a
  sprite with their muzzle flash. Bodies and idle barrels stay visible.
  Ambient lights, actor lamps, enemy telegraphs and unknown sources retain
  stock parameters. Some gradients and shared particles may remain bright.
  Coverage has been tested offline. If hostile attacks or warnings change,
  disable dimming, click Apply changes, then report the map, enemy, skills,
  both levels and whether the comfort preset was active.

Optional comfort preset
  Leave this off for selective dimming only. The preset limits flashes
  globally and disables shake, bloom and heat. It can change how hostile
  glows look. It leaves particle intensity and ambient brightness alone.
  Confirmation applies it separately to %LOCALAPPDATA%\Chronicon\options.cfg.
  ChroniconComfort-v1.bak stores the four old values alongside that file.
  Use Undo preset separately from Restore original. Later manual edits
  to those options are retained.

Choosing mods
  High refresh rate works independently of the UI mod and keeps data.win intact.
  Use Direct3D 11 feature level 11.0 or higher, a 120–240 Hz display mode,
  in-game VSync, a single viewport and a focused game window. Test in solo play.
  Game logic stays at 60 updates per second. The camera, supported moving
  objects and world labels get intermediate positions. Sprite animations
  retain their original poses. Under load, some extra frames may be skipped.
  The target follows the refresh rate reported by the game, rounded to the
  nearest Hz. A reported 239.76 Hz targets 240 Hz. Other rates such as 60,
  100 and 360 Hz, VSync off, loss of focus or split screen disable this mode.
  At 240 Hz each logic step can submit up to four images. CPU load may rise
  above 180 Hz. Try a lower supported mode if needed. Tests at 240 Hz used
  offscreen GPU rendering. Actual display performance still needs field tests.

  Simplified Chinese UI adjusts fonts and layout in menus, quests, item cards
  and dialogue. Choose Simplified Chinese in game. Set HUD Max Scale,
  Inventory Max Scale and Misc. Text Scale (dialogue) to 4× EACH. Tooltip/Card
  Max Scale is separate. The UI component leaves preferences untouched.
  Lower values keep manual scaling for that setting.

      Game resolution    Panel scale    Target body text    Quest panel
      1920×1080            2.25×               18 px           360 px
      2560×1440            3.00×               24 px           480 px
      3840×2160            4.50×               36 px           720 px

  Resource bars, action slots and inventory cells scale with the panels.
  The quest tracker and minimap adjust to the resolution. Other resolutions
  retain native layout scaling. Fullscreen uses a borderless window to help
  avoid shrinking when the IME opens. This component alone keeps native
  frame timing. For other languages, enable High refresh rate alone.

  All three mods work together. Only selected components stay active.

Backups and recovery
  Keep about 1 GB free. The installer builds patched files locally from your
  game. Original files are verified and kept in ChroniconModBackup-27687625
  under the game folder. Preserve the two .original files while mods are active.
  Backups remain after removal. Once you confirm restoration, you can archive
  them. The installer does not launch the game, read saves or upload data.
  The installer is unsigned. Compare the hashes with SHA256SUMS.txt
  before running it. If in doubt, stop and keep security software enabled.

  • If an installation was interrupted, click Recheck, then Restore original if available.
    Close any processes holding the game files before trying again.
  • For missing or damaged files, keep backups and other mods, verify game files
    through Steam, rename the old backup directory to keep it, then recheck.
    Steam verification can update the game or overwrite other mods.
  • For a new Steam build, wait for a compatible version. Do not replace updated
    game files with old backups.
  • To report issues, include your GPU, display mode, scale, scene and steps.
    High refresh writes numerical counters to Motion.log in the backup folder.
    Copy relevant lines after exiting and before restarting. target_hz is the
    target. xv_presents × 1000 / t_ms estimates high-refresh submissions per
    second. It does not prove every submission was displayed. Never post game
    files, backups or saves.

Unofficial community release candidate. A local copy of Chronicon is required.
Game page  https://store.steampowered.com/app/375480/Chronicon/
Noto Sans SC and Noto Serif SC notices and the SIL OFL 1.1 are in FONT-NOTICES.txt.
License text  https://openfontlicense.org/open-font-license-official-text/
