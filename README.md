# PocketClock

A clock screensaver plugin for the PSP home menu (XMB), with a settings app.

<p align="center">
  <img src="preview.png" alt="PocketClock preview" width="640" />
</p>

## Download

| XMB plugin | Settings app |
|:---:|:---:|
| [![Get it on PSPStore](https://pspstore.baboonlabs.io/badge.svg)](https://pspstore.baboonlabs.io/app/pocketclock) | [![Get it on PSPStore](https://pspstore.baboonlabs.io/badge.svg)](https://pspstore.baboonlabs.io/app/pocketclock-settings) |

> **Experimental.** The plugin patches system functions and can freeze your PSP. Read *Recovery* before installing.

## Features
- Flip, digital and analog designs
- 4 background themes and 7 accent colors
- 12/24-hour time, seconds, date
- Battery percentage
- File name of the last opened song or video
- 4 clock fonts and 4 date fonts (new in 1.1.0, not yet tested on hardware)
- Starts when idle, or by a button hold
- Settings app with live preview

## Status
First version tested on a PSP-2001 with custom firmware 6.61 ARK-5 cIPL. Other models and firmware are untested.

## Install
Needs a PSP with custom firmware (ARK).

1. Back up `SEPLUGINS/PLUGINS.TXT` on your memory stick.
2. Copy the contents of `release/` to the root of the memory stick.
3. Add this line to `SEPLUGINS/PLUGINS.TXT`:

       vsh, ms0:/seplugins/pocketclock.prx, on

4. Disable other clock or screensaver plugins.
5. Fully restart the PSP. Wait about 15 seconds on the home menu.

PSP Go internal storage: use `ef0:` in that line (untested).

## Using the clock
Hold **SELECT**, or **L + R**, for 1 second and let go. It also starts after the idle delay (default 60 s).

| Button while the clock is open | Effect |
|---|---|
| L / R | Stays open; the press reaches the player (previous / next) |
| START | Stays open; the press reaches the player (play / pause) |
| SELECT | Stays open |
| D-pad, face buttons | Closes the clock; the press also reaches the XMB |

L + R as a shortcut may also skip a track.

## Settings
Open **PocketClock Settings** from the Game menu.

| Button | Action |
|---|---|
| Up / Down | Choose a setting |
| Left / Right | Change it |
| Hold Square | Hide the menu to preview |
| X | Save |
| HOME | Exit |

Changes apply the next time the clock starts. "Adjust minutes" and "Adjust days" change only the clock's display, not the PSP's system time.

## Songs
Name files like `Artist - Song.mp3`. Detected types: mp3, mp4, m4a, wma, aac. Only the memory stick is watched. The name shown is the last media file opened, so browsing may show a different one. Non-English characters appear as `?`.

## Known limits
- The clock may not appear, or may flicker, during video playback.
- It starts during videos too once the idle delay passes.
- It uses about 1.1 MB while showing (about 0.55 MB if memory is short).
- Battery is hidden or shows `--%` if the PSP reports no reading.
- Works on the XMB only, not in games.

## Recovery
If the home menu freezes or goes black: power off, hold **R** while powering on to open ARK recovery, and disable the plugin. Or connect the memory stick to a computer and delete the line from `PLUGINS.TXT`.

## Build from source
Install [PSPDEV](https://github.com/pspdev/pspdev), set `PSPDEV`, add `$PSPDEV/bin` to `PATH`, then run `./build.sh`.

## Layout
- `plugin/` XMB plugin source
- `app/` settings app source and XMB artwork
- `release/` ready-to-copy files

## Publishing on GitHub
Create an empty repository, then in this folder:

    git init
    git add .
    git commit -m "First release"
    git branch -M main
    git remote add origin https://github.com/YOUR-NAME/PocketClock.git
    git push -u origin main

## Contributing
Bug reports are welcome. Include your PSP model, firmware, what you did and what happened.

## Credits
Written with the help of Claude (AI). The look was inspired by flip clocks such as Fliqlo and the TimeFlip plugin; no code from either is used. Built with PSPSDK, including its debug font.

## License
MIT, see `LICENSE`.

Fonts: Anton and Bebas Neue (SIL OFL 1.1), DejaVu (DejaVu Fonts License).
