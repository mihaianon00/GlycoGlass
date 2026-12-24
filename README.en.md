<p align="center"><img src="img/en-sticla.jpg" alt="GlycoGlass, Glass theme" width="100%"></p>

<h1 align="center">GlycoGlass</h1>

<p align="center"><b>Your glucose, in the middle of a beautiful laptop.</b><br>A bar, a notch, themes and widgets for Windows, made for people with diabetes: adults, kids, gamers and those who care for them.</p>

<p align="center"><a href="README.md"><b>Română</b></a> · <a href="GHID.md">Full guide (Romanian)</a> · <a href="CONFIDENTIALITATE.md">Privacy (Romanian)</a> · <a href="LICENSE">Licence</a></p>

> [!WARNING]
> **Experimental software. Not a medical device.** It has no CE mark, comes with no warranty of any kind, and you use it at your own risk.
>
> **Don't make medical decisions from it**: no doses, no treatment, no diagnosis. Values, the estimate and the alarms can be wrong, late or missing. Check your sensor's official app or a glucose meter, and keep the alarms of your sensor, phone and pump on.
>
> Read the [full warning](AVERTIZARE.md#english).

## What it does

- **Glucose always in sight**, read from Nightscout or **straight from your phone, even without internet** ([how to connect it](CONECTARE.en.md): xDrip+, Glucy, Juggluco, GlucoDataHandler, over Bluetooth, a USB cable, a hotspot or Wi-Fi): value, arrow, chart, time in range, active insulin, last dose, sensor age.
- **Seven alarms, in steps**: a yellow edge, then red or orange, and for the serious ones **the whole screen**, over a game or your work. They look and sound the same in every theme and every threshold can be changed.
- **The alarms stay on when you leave**: go back to Windows and they keep working, with your glucose in an icon next to the clock.
- **A help button** in every theme: a message to your person with glucose, time, active insulin, carbs and place; WhatsApp, phone, and a short way to 112. The program cannot call 112 by itself; the call is made from a phone.
- **Seven themes** with their own icons, wallpaper, bars and panels, plus warm, cool, modern, soft or your own colours. In the **Christmas** theme it snows and a carol plays; a golden bell starts and stops it.
- **Spatial**: three glass panels, with your glucose in the middle, your day on the left and the control centre on the right.
- **Kids**: Momo the monkey answers the child's questions, aloud too and without internet; stars the child asks for and an adult gives with a code, for care rather than for a number; a green zone and a big “I don't feel well” button.
- **Flowers**: a quiet melody started from a flower, and Iris, with 16 cards about women's health and diabetes (periods, pregnancy, menopause, infections, heart), each with its official source.
- **Short reminders** based on diabetes guides: water, movement, feet, check-ups. **Off by default**; you turn on only what you want.
- **Your own wallpaper**: use your pictures instead of the theme's. They stay on the laptop.
- **Menus drawn for each theme** on right click, and round buttons on the windows of other programs.
- **Gamers**: system status, during the game too, a pre-match checklist, breaks, and glucose in a corner of the game.
- **A free assistant** (Google AI Mode or Duck.ai), or your own key, local or in the cloud. Your glucose is never sent to it.
- **Your diabetes groups**, one press away.
- **Back to Windows** with `Ctrl + Alt + B`, exactly as it was, and back to GlycoGlass the same way.
- **English and Romanian**, chosen at first start or in Settings.
- **Written in C++** (C++20), native for Windows, with no external libraries. That is why it is small.

<table>
<tr><td><img src="img/en-spatial.jpg" alt="Spatial theme"></td><td><img src="img/en-copii.jpg" alt="Kids theme"></td></tr>
<tr><td><img src="img/en-jucatori.jpg" alt="Gamers theme"></td><td><img src="img/tema-flori.jpg" alt="Flowers theme"></td></tr>
</table>

## Install

1. Download `GlycoGlass-instalare.exe` from [releases](../../releases).
2. Open it, pick English at the top right, press **Install**. It needs no administrator password.
3. Answer a few questions, one per screen. For glucose, paste your Nightscout address.

<img src="img/en-pornire.jpg" alt="First start: paste the Nightscout address and see your glucose at once" width="70%">

To remove it: Windows Settings → Apps → GlycoGlass → Uninstall. You choose whether your data stays or goes.

### Why Windows or your antivirus may warn you

The program is **not digitally signed yet**, so Windows may show “Windows protected your PC” and an antivirus may raise a false alarm. Don't turn your antivirus off: compare the SHA-256 written next to each version, then choose **More info → Run anyway**.

<!-- VIRUSTOTAL -->

## How much it uses

Made on Windows 11 and also tried on a real Windows 10 (22H2, the last version, in a virtual computer): installing, updating, all seven themes, the bars, the alarm, restart and uninstalling. Sound, sleep, Wi-Fi and Bluetooth could not be tried there. It should run from version 1809 on.

Measured on 23 December 2026 on a Windows 11 laptop with a 3072×1920 screen, with made-up data and effects off. Private memory, used only by the program.

| What | Memory | Processor, idle |
|---|---|---|
| Everything you see (`app.exe`) in Glass, Christmas, Flowers, Jungle, Kids | 13–14 MB | at most 0.01% of the whole laptop |
| Gamers theme | 22 MB | about 0.03% |
| Spatial theme, with large glass panels | 26 MB | about 0.03% |
| The alarm guard (`guard.exe`) | about 3 MB | about 0.01% |

Opening many panels in a row briefly raises it to 30–42 MB. Moving effects use more processor; on battery they run slower, and you can turn them off. It is small because it is native C++, with no browser inside and no added libraries.

## Your data stays yours

No account, no statistics, no ads, nothing sent to the authors. The program talks only to your own Nightscout or phone and, if you choose so, to the person who helps you, the assistant, your groups and GitHub, which it asks once a day about a new version. **Settings → Data → My data** shows what is kept, what leaves and where it goes; you can save a copy or delete everything. An automatic test fails if a new, undeclared connection appears in the code.

## Shortcuts

| Keys | What they do |
|---|---|
| `Ctrl + Alt + H` | Help |
| `Ctrl + Alt + B` | Windows ↔ GlycoGlass |
| `Ctrl + Alt + G` | bring the HUD over other windows |
| `Alt + Space` | Programs |

## Build it

Native C++20, no external libraries. You need Visual Studio 2022 Build Tools with the C++ tools and CMake.

```powershell
.\build.cmd release none     # app.exe, guard.exe and the installer, in build\release
.\build.cmd debug            # builds and runs every test (also needs Python, for the test server)
.\build\release\app.exe --demo steady --fara-sunet --limba en   # made-up data: steady, falling, low, very_low, high, old
```

## Medical rules, plainly

Under the EU Medical Device Regulation, software that raises alarms from a person's data is likely a medical device. GlycoGlass is not certified as one. It is a personal project, used at your own risk; see the [full warning](AVERTIZARE.md#english) and [NORME.md](NORME.md) (Romanian).

## Licence

[GNU GPL v3.0](LICENSE), with **no warranty**. Copyright (C) 2026 the GlycoGlass authors.

Windows, WhatsApp, Telegram, Google, Facebook, Nightscout and other names belong to their owners. GlycoGlass is not affiliated with them.
