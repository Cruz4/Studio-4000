# Studio 4000

**A free digital audio workstation for Windows.** Record vocals and instruments, arrange takes, edit MIDI, and mix with built-in effects or VST3 plug-ins. Invite another musician into a live session with a room code.

[Download for Windows](https://github.com/Cruz4/Studio-4000/releases/latest) · [First session guide](docs/HOW-TO.md) · [Release notes](NEWS.md) · [Support](mailto:akasheet.support@gmail.com)

## Get started

1. Open the [latest release](https://github.com/Cruz4/Studio-4000/releases/latest) and download the file ending in **win64.zip** under **Assets**.
2. Extract the entire folder to a location you can write to. Keep the files together and open **Studio 4000.exe**.
3. Open **Help → How Studio 4000 works** to set up your first session.

I built Studio 4000 because making music should be possible without a subscription. You can use the app without an account and release your music without paying me a fee. The music you make is yours.

When a song is ready to meet people, take it to [AKAsheet](https://akasheet.com/?ref=studio4000). It is a new social place where artists can share and sell their music, discover other artists, and connect. It also has a smart notebook with AI tools and pathways. The same mark sits in the top bar, just before search.

If Studio 4000 is useful, you can [buy me a coffee](https://buymeacoffee.com/b4bdev). That is optional. The app stays free either way.

Found a bug, or have an idea? Write to [akasheet.support@gmail.com](mailto:akasheet.support@gmail.com). The same link is under Help inside the app. Everything is still being tested and suggestions and feedback are highly welcomed.

![Welcome](docs/screenshots/welcome.png)

![Arrangement](docs/screenshots/arrange-preview.png)

![Mixer](docs/screenshots/mixer.png)

## Features

- Audio, instrument, bus, and FX-return tracks, with a mixer whose faders stay the same height
- Loop recording, takes, comping, clip nudge, and Move, Time, Split, Slip, and Erase tools
- Built-in instruments, a piano roll, and computer-keyboard playing
- Built-in effects, including a parametric EQ with a real spectrum, plus Airwindows and your own VST3 plug-ins
- Several effect windows open at once, drag-to-reorder tracks and effects, and a named undo history
- Smart Mix on this computer: gain, balance, vocal ducking, and a loudness target, as one undo step
- An assistant that stays off until you add your own model key. Studio 4000 does not charge for that key
- Live sessions with a room code, voice, and screen share. The app hosts the connection; send the code and the other person joins
- An in-app guide: Help → How Studio 4000 works

## Updates and sharing

Published Windows copies check for updates online at startup. Use **Help → Check for updates** to check manually or **Help → What's new** to read the notes. Only official releases from this repository feed the updater. Editing a fork or merging source changes does not publish a build.

Share the [official download link](https://github.com/Cruz4/Studio-4000/releases/latest) with collaborators. To play together, one person hosts a session and shares the room code with the other.

## Build

Windows, Visual Studio 2022 with the C++ workload, CMake, and Node.js 18 or newer.

```powershell
.\tools\fetch-deps.ps1
.\build.ps1
.\tools\package.ps1 -Install
```

`fetch-deps.ps1` clones [Tracktion Engine](https://github.com/Tracktion/tracktion_engine) at the commit this app is written against and applies the project's patches. The script also downloads the official ASIO SDK and the WebView2 package. Windows releases require ASIO support. Details are in the how-to.

## Notices

- [LICENSE](LICENSE) — free use of the app, and what that does not cover
- [DISCLAIMER.md](DISCLAIMER.md) — no warranty, trademarks, and what the app is not
- [PRIVACY.md](PRIVACY.md) — projects, keys, and live sessions stay where you put them
- [NOTICE.md](NOTICE.md) — JUCE, Tracktion Engine, Airwindows, SoundTouch, and the ASIO SDK

Studio 4000 is operated by COMMODIOUS WORKS LLC.

© 2026 COMMODIOUS WORKS LLC. All rights reserved.

Studio 4000 was built from scratch. It is not made by Steinberg, JUCE, Tracktion, or Airwindows. VST is a registered trademark of Steinberg Media Technologies GmbH. ASIO is a trademark of Steinberg.

## Tip

[buymeacoffee.com/b4bdev](https://buymeacoffee.com/b4bdev)
