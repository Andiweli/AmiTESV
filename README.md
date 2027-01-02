# AmiTESV

*The Elder Scrolls V: Skyrim* on the **Amiga**, with a PiStorm and AmigaOS 3.x. It is a port of
[ouyaRim](https://github.com/Andiweli/ouyaRim), the OUYA version of
[OpenSK-Vita](https://github.com/j-w-i/OpenSK-Vita), a Skyrim engine written from scratch for the PlayStation Vita, and it
plays your own copy of the game. It draws with OpenGL ES through ogles3.library on the PiStorm.

![OS](https://img.shields.io/badge/AmigaOS%203.x-green)
![Architecture](https://img.shields.io/badge/architecture-68k-orange.svg)
![AI](https://img.shields.io/badge/AI-assisted%20coding-6e7781)
![Controls](https://img.shields.io/badge/Controls-Keyboard%20%2B%20Mouse-blueviolet)

> [!NOTE]
> AmiTESV is meant more as a **proof of concept** than as a game to play from start to finish. Then again, you never know:
> maybe somebody will play it through? If that's you, please let us know! [Take a look at the preview video](https://youtu.be/u01OINrM5Bk).

> [!IMPORTANT]
> **You need your own copy of Skyrim.** Nothing here contains the game's files, and what the converter makes from yours is
> for you alone: please don't share it. AmiTESV is an unofficial fan project, not affiliated with or endorsed by Bethesda
> Softworks or ZeniMax Media.

## What you need

- An Amiga with a PiStorm and a CM4 or Raspberry Pi 4, running Emu68
- Picasso96 with a 32-bit screen mode
- AHI 4.18 (or higher, not tested) 
- About 450 MB of free Fast RAM
- About 9 GB of disk space, 7 GB without the add-ons, or 1 GB for Riverwood only
- A Windows 10 or 11 PC (64-bit) to prepare the game data once
- Skyrim, installed with Steam: the game of **2011** with or without its add-ons (Legendary Edition), the **Special Edition** or
  the **Anniversary Edition**

The OpenGL library, ogles3.library, comes with the download in the folder `libs`. There is nothing to install: the game uses it by
itself if it is newer than yours in `LIBS:`.

> [!NOTE]
> No sound card? In the AHI preferences, set Unit 0 to a 14-bit Paula mode (e.g. "Paula: Fast 14 bit stereo++ calibrated"), as 8-bit modes produce an audible background hiss.

It is developed for and tested on an Amiga 1200 with a CM4. There version 1.3.0b runs at 35 to 40 pictures per second while
you stand still and at 22 to 32 while you move. The game asks for the screen mode at the first start.
Hold down a Shift key while it starts to choose another one.

## Preparing the game data

The Amiga can't read Skyrim as it is installed. The **AmiTESV-Converter** makes the data on a PC.

1. Download `AmiTESV-Converter-<version>.zip` from the [latest release](https://github.com/Andiweli/AmiTESV/releases/latest) and
   unpack it to a drive with about 21 GB of free space.
2. Double-click `AmiTESV-Converter.bat`. If Windows says that it protected your PC, choose **More info**, then
   **Run anyway**: the programs are not signed.
3. Answer the questions with a number, or press Enter for the suggested answer:
   - *What do you want on the Amiga?* The whole game, or only Riverwood
   - *Your Skyrim has add-ons: ... Do you want them on the Amiga, too?* Dawnguard, Hearthfire and Dragonborn take 2.2 GB.
     A saved game made with them needs them from then on
   - *Do you want the voices of all other people, too?* They take 2.8 GB, with the add-ons 3.4 GB. Without them most people
     outside Riverwood and Whiterun are silent, but the subtitles are there
   - *Which language?* Asked only if your Skyrim has more than one
4. Wait, from a few minutes to half an hour. You can close the window at any time: the next start goes on where it stopped.

**It finds Skyrim by itself.** The converter looks through your Steam libraries and only asks for the folder if it finds nothing.
The line `Skyrim:` in its window shows which installation it uses. That folder is only read, never changed. If you have both
editions, it asks which one to take.

**The Special Edition** gives the same game as the one of 2011: its larger pictures get smaller for the Amiga anyway, and what
comes from the Creation Club is left out. It has the texts of nine languages, but the voices of one or two.

**It needs ffmpeg** for music and voices. If ffmpeg is missing, the converter offers to let Windows install it.

**Everything it makes stays in the converter's own folder:**

| Folder | What it is |
|---|---|
| `Data` | The finished data. Copy this folder to the Amiga, into the folder `AmiTESV`, next to the program. It appears only at the very end |
| `Data-new-only` | Only after converting again: just the files that changed since the last time. Copy its contents into `Data` on the Amiga instead of copying everything again |
| `Work` | Work in progress, about 10 GB. You can delete it when you are done; the next run then starts from the beginning |

If the converter says that programs are missing in `bin`, your virus scanner has probably removed them. Restore them in
**Windows Security > Virus & threat protection > Protection history** and start again.

## Starting the game

1. Unpack `AmiTESV-<version>.zip` from the [latest release](https://github.com/Andiweli/AmiTESV/releases/latest) and copy the folder
   `AmiTESV` to the Amiga.
2. Copy the folder `Data` into it.
3. Close other 3D programs, open the folder on the Workbench and double-click the icon `AmiTESV`. If the Workbench does not
   show the folder, choose **Window > Show > All Files**.

   Or start it from a shell (with your own path):

   ```
   cd Work:AmiTESV
   Stack 200000
   AmiTESV
   ```

> [!TIP]
> Use a **USB stick** to bring the 7 to 9 GB of game data to the Amiga. Plug it into the PiStorm breakout board at the back of
> the Amiga. The stick needs a format that both your PC and your Amiga can read.

`Settings.txt` has the settings: `sound` (0 = off), `mouse` (speed in percent), `smooth` (0 = every step of the mouse turns the view at once), `splash` (start picture on the Workbench, 0 =
off), `intro` (the film with the Bethesda logo before the title menu, 0 = off), `bars` (1 = a 16:9 picture with black bars on
4:3, 5:4 and 16:10 screens, which are filled otherwise), `screen` (the size of the game's screen, for example `854x480`;
AmiTESV writes your choice here, `ask` = choose at every start), `log` (1 = show the log in the shell) and `profile` (1 = measure
where the time goes and write `Profile.bin` at the end). While it measures, a virus checker may report the changed vector
`Level_3 Autovector`: that is the measurement.

The sound goes through unit 0 of AHI. If you hear a constant hiss from the title menu on, it plays with 8 bits: choose a mode
with 14 bits as described [above](#what-you-need), and the hiss is almost gone. `Saves/log.txt` names the mode in use.

What belongs to the Amiga only has its own page in the game, **System > Settings > Amiga**:

| Switch | What it does | At first |
|---|---|---|
| **FPS Counter** | The pictures per second in the top right corner: green, or red below 10 | off |
| **Far View** | Off, small things and people in the distance vanish sooner. That gives some frame rate | on |
| **Clouds and Fog** | The banks of clouds around the mountains and the mist over water, in valleys and in caves. They cost frame rate | off |
| **Character Shadows** | People and animals throw shadows. They cost frame rate | off |
| **Object Shadows** | Houses, trees, rocks and other things around you throw shadows on the ground. They cost frame rate | off |
| **Particles** | Off, there are no sparks, smoke, spray, dust and blown snow. That gives some frame rate, most of all in the snowy mountains. Flames, candles and magic stay | on |
| **Anti-Aliasing** | Smooths jagged edges. **FXAA** works on the finished picture, leaves and grass included, and makes it a little softer. **MSAA** (4x) smooths the edges of models and keeps the rest sharp | off |
| **V-Sync** | Against breaks in the picture when you turn quickly (tearing). It needs `VideoCore.card` 2.0 to be fast, see below | off |
| **Swap Audio L/R** | For sound cards that have left and right the wrong way round | off |

All of them can be changed while you play. The picture stops for a moment when MSAA or V-Sync goes on or off.

**V-Sync and `VideoCore.card`:** up to version 1.5 this driver of Picasso96 has the processor wait for the display at every
picture. On a 60 Hz display the game then runs at 30, 20 or 15 pictures per second and nothing in between: 24 become 20. Version 2.0
lets the processor go on. It is part of [Emu68-tools 26.0](https://github.com/michalsc/Emu68-tools/releases/tag/v26.0) and
needs `gic400.library` 1.3 or newer, which Emu68 26.0 brings along. `Start.txt` names the versions you have. With an older one, leave V-Sync off if frame rate matters more to you than tearing.

Measured on an Amiga 1200 with a CM4, in frames per second:

| | Standing | Moving |
|---|---|---|
| V-Sync off (`VideoCore.card` 1.5) | 35 to 40 | 22 to 32 |
| V-Sync on, `VideoCore.card` 1.5 | 25 to 30 | 16 to 25 |
| V-Sync on, `VideoCore.card` 2.0 | 33 to 38 | 22 to 38 |
| V-Sync and FXAA on, `VideoCore.card` 2.0 | 34 to 39 | 23 to 36 |

FXAA costs nothing that can be measured.

The FPS counter can also be switched on with the tooltype `FPS` in the icon `AmiTESV`, for a start from the shell, too.
In the icon of the download it reads `(FPS)`, which leaves it to the switch in the game. To change it, select the icon, choose
**Icons > Information** and remove the brackets.

### Updating

Delete the folders `libs` and `shaders` on the Amiga, then copy `AmiTESV`, `ReadMe.txt` and the new folders `libs` and `shaders`
from the ZIP file into the folder `AmiTESV`. `Data`, `Saves` and `Settings.txt` stay.

Some versions also bring new game data. Unpack the new converter over the old one's folder, start it again and copy the contents of
`Data-new-only` into `Data` on the Amiga:

- **For 1.5.0 and 1.5.1** nearly all of it is new. Data made with the converter 1.5.0 is right for 1.5.1, too. The old data still
  works, but without the add-ons and without some of the corrections. With data from before 1.4.0 the film before the title is
  missing, too, books have no pictures, animals don't sleep or graze, and guards don't walk their patrols
- **Coming from an older version:** converting again is recommended. The old data still works, but some new things in the picture are
  missing

What is new is in the [changelog](CHANGELOG.md).

### Coming from 1.1.3a

Its files had German names. Copy the new program over the old folder and start it once: it renames `Daten` to `Data` and
`Spielstand` to `Saves` by itself. Saved games stay.

Converting the game data again is recommended. The old data still works, but some armour and robes stay invisible on your
character with it. Rename the converter's folder `AmiTESV-Konverter` to `AmiTESV-Converter` before you unpack the new one over it.

## Controls

| Key | Action | Key | Action |
|---|---|---|---|
| W A S D | Walk | Mouse | Look around |
| Shift | Sprint | Left / right mouse button | Right / left hand |
| Space | Jump | E or Return | Use, talk, OK |
| Backspace | Back | R | Draw or put away your weapon |
| C or Ctrl | Sneak | F | First / third person |
| X | Shout | T | Wait, rest |
| Tab | Inventory, magic, ... | Q | Favourites |
| Cursor keys | Move in menus | Esc | Game menu, back, end a conversation |
| I | Inventory | P | Magic |
| M | Map | / | Skills (the key left of the right Shift key) |
| J | Game menu | F5 / F9 | Quick save / load |
| F10 | Quit at once | | |

The middle mouse button changes between first and third person, too. In the inventory T charges a weapon.

All menus work with the mouse as well. The left button chooses, uses and takes, also the keys shown at the bottom of the screen;
a weapon or spell goes into the right hand. The right button goes back, or puts a weapon or spell into the left hand. Lists move
on when the pointer rests on the first or last line you see. The wheel moves the choice up and down in menus and conversations,
and a left click then takes it. During the game itself the wheel does nothing. To turn an item, hold the left button beside the
lists. In a book, a click on the right or left half turns the page. At a lock the mouse moves the pick and the left button turns
the lock.

You can change the keys in the game under **System > Controls**: choose a line with E and press the new key. If another line had
that key, the two swap, and Space brings back the usual ones. W A S D, Esc, F5, F9, F10, the cursor keys and the keys inside
menus stay as they are. To sleep, use a free bed with E.

On the map the mouse moves the pointer, and the edges of the screen scroll. A click on a place travels there or sets the marker,
the wheel or + and - on the numeric keypad zoom, and the right button held turns the view. Tab closes the character menu and what
you opened from it.

In the game menu, Tab or X goes to the next page and Shift to the previous one. Your character's name is typed on the keyboard.

## If something goes wrong

Please keep `Start.txt`, `Trace.txt`, `Crash.txt` and `Hang.txt` (as far as they exist), `Saves/log.txt` and `T:ogles3.log`.
If the picture freezes, wait half a minute before you restart the Amiga: the program then writes `Hang.txt`.

## Building

Everything of the Amiga is in [`amiga`](amiga), the renderer in `android/app/src/main/cpp/android` and the engine it uses in
`android/app/src/main/cpp/opensk`. The other folders come from OpenSK-Vita and ouyaRim.

- `amiga/build.sh` builds the program. It needs m68k-amigaos-gcc with clib2 and the SDK of ogles3.library.
- `amiga/shaders/make.py` compiles the shaders in advance, for the folder `shaders` of the download.
- `amiga/pc/package.sh` packs the converter, from the Windows release of OpenSK-Vita and the programs changed here.

## Credits and licence

- [OpenSK-Vita](https://github.com/j-w-i/OpenSK-Vita) by J_W_I_: the engine and the converter
- [ouyaRim](https://github.com/Andiweli/ouyaRim): the OpenGL ES renderer this port builds on
- [ogles3](https://github.com/ladislawv/ogles3) by Ladislav Vojnic and Aleksandar Vojnic: OpenGL ES on the PiStorm

The code is under the [MIT licence](LICENSE). The libraries that come with it have their own licences, in the folder `licences`
of the download.
