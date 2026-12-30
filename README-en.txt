Chronicon Community Mods  /  1.1 beta
High refresh rate  +  Simplified Chinese UI

Requirements
  Steam for Windows x64, game version 1.63.2, build 27687625.
  We recommend Windows 10 or 11 with .NET Framework 4.8.
  Both game files must match a known pair. Remove other mods that change
  Chronicon.exe or data.win first. Use the top-right button to switch language.

Installation
  1. Close the game and wait for Steam downloads to finish. If upgrading from
     community 1.0 beta, keep its backups. For any other patch, restore the
     original files using the tool that installed it.
  2. Extract the ZIP and open ChroniconMods.exe. Check the detected location.
     If necessary, browse to the folder containing Chronicon.exe and data.win.
  3. Once verified, toggle the mods you want and click Apply changes, even
     when upgrading from 1.0. Wait for verification to finish and start the
     game from Steam. To change mods later,
     close the game, choose the new combination and apply again.
  4. Click Restore original to uninstall. Restore before a game update, a
     Steam file verification or a switch to another mod where possible.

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
  Max Scale is separate. The installer leaves preferences untouched.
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

  Both switches can be enabled together. Only selected components stay active.

Backups and recovery
  Keep about 1 GB free. The installer builds patched files locally from your
  game. Original files are verified and kept in ChroniconModBackup-27687625
  under the game folder. Preserve the two .original files while mods are active.
  Backups remain after removal. Once you confirm restoration, you can archive
  them. The installer does not launch the game, read saves or upload data.
  The installer is unsigned. Compare the archive SHA-256 against the release
  post before running it. If in doubt, stop and keep security software enabled.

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

Unofficial community beta. A local copy of Chronicon is required.
Game page  https://store.steampowered.com/app/375480/Chronicon/
Noto Sans SC and Noto Serif SC notices and the SIL OFL 1.1 are in FONT-NOTICES.txt.
License text  https://openfontlicense.org/open-font-license-official-text/
