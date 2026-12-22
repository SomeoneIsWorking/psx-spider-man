# Spider-Man Revamped Collection

Play Neversoft's *Spider-Man* and Vicarious Visions' *Spider-Man 2: Enter Electro* on your PC, from your own
PlayStation discs. One program holds both and asks which one to play.

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched. Both games.
- **60 fps in Spider-Man.** The original runs at 30; the frames in between are drawn from the game's own movement.
  Enter Electro still runs at its original rate.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Autosave and Continue.** Where the originals stop between levels to ask about saving, the games save by
  themselves. The title menu starts with Continue.
- **Web zip up walls**, an option for R1.

## What you need

A disc image of each game you want to play; one is enough to start. No game files come with the download.

| Game | Version | Disc |
|---|---|---|
| Spider-Man | USA | `SLUS_008.75` |
| Spider-Man 2: Enter Electro | USA | `SLUS_013.78` |

Other regions and revisions are refused. The current release reads `.chd` images only. The next one also reads
`.bin`/`.cue`.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-spider-man/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-x86_64.zip`: unpack it and open the app; macOS asks you to allow it the first time |

   The files of this release still carry the older name, Classic Collection.

2. The first screen asks for your disc image. Choose it once; the program remembers it.

   It needs a graphics card with Vulkan support.

Play with a controller or the keyboard. Esc opens the port's own menu, with the picture settings and the options
above; F11 switches full screen.

| PlayStation button | Key |
|---|---|
| D-pad | Arrow keys or W A S D |
| Cross, Circle, Square, Triangle | K, L, J, I |
| L1, R1, L2, R2 | Q, E, 1, 3 |
| Start, Select | Enter, Right Shift or Tab |

## Known problems

In v0.2.1, the current release:

- Nobody has confirmed a full playthrough of this version yet, so something later in the game may still break. This is
  true of both games.
- Voice clips that belong to other scenes can play after a music or voice track ends.
- On a wall, the web zip option takes R1 away from the game's own zip to the ceiling. Turn it off if you miss that
  move.
- Spider-Man can drop frames.
- The macOS version has not been tried on a real Mac by us.

Press B in the game to save a report of what went wrong, or [open an
issue](https://github.com/SomeoneIsWorking/psx-spider-man/issues).

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the games, who hold all rights to them.

Built with AI assistance (Claude and other LLMs).
