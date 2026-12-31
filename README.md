# Spider-Man Revamped Collection

Play Neversoft's *Spider-Man* and Vicarious Visions' *Spider-Man 2: Enter Electro* on your PC, from your own
PlayStation discs. One program holds both and asks which one to play.

[![Watch the trailer](docs/media/trailer.jpg)](https://youtu.be/w2QuTQ0jjNc)
*[Watch the trailer](https://youtu.be/w2QuTQ0jjNc) (33 seconds), or its [upright version](https://youtube.com/shorts/rc1XVq_mp2o) for phones.*

| Spider-Man | Spider-Man 2: Enter Electro |
|---|---|
| ![Spider-Man swinging over a rooftop at 16:9](docs/media/spider-man-swing.jpg) | ![Beast and Spider-Man on a roof at 16:9](docs/media/enter-electro-beast.jpg) |
| ![Spider-Man climbing a radio mast at 16:9](docs/media/spider-man-tower.jpg) | ![Spider-Man crouching on a roof at 16:9](docs/media/enter-electro-roof.jpg) |

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched, and the health bar, web count and
  compass sit at the edges of the picture. Both games.
- **60 fps in both games.** The originals run at 30; the frames in between are drawn from the game's own movement.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Autosave and Continue.** Where the originals stop between levels to ask about saving, the games save by
  themselves. The title menu starts with Continue.
- **Controls of its own.** Keyboard and mouse, controller and touch each have a layout made for these games.
- **A camera you turn.** The right stick, the mouse or a drag on the screen turns the view around Spider-Man, on the
  ground, on walls and ceilings and in the air. It is one option you can turn off.
- **One options menu.** OPTIONS in the title menu and the pause menu holds the picture, sound, controls and saves, in the
  games' own look.
- **Quick save and load.** At any moment of a level.
- **More web zips.** On a wall, Swing zips up it. While you aim, Zip goes to the point you aim at. Both are one option
  you can turn off.
- **Saves without a memory card.** The menus talk about saved games, and nothing asks you to insert or format a card.
- **Aiming with the mouse or the stick.** The web and the web zip follow every movement of the mouse.
- **Straight textures.** Buildings and streets do not bend or swim as they do on the PlayStation.
- **Speed up.** The game runs two, three or four times as fast while a key is held.
- **Touch controls** with buttons made for these games, shown at the first touch.
- **Steady 3D.** Textures stay straight and edges still; one switch in the menu brings the console's look back.
- **Updates itself.** The menu says when a newer version is out, and installs it when you ask. On Windows and Linux.

## What you need

A disc image of each game you want to play; one is enough to start. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| Spider-Man | USA | `SLUS_008.75` | `BF1C7EFF` |
| Spider-Man 2: Enter Electro | USA | `SLUS_013.78` | `CBEE4C23` |

Other regions and revisions are refused. The image can be a `.chd` or a `.bin`/`.cue`. The CRC32 is that of the disc's
raw data track, the `.bin` file; a `.chd` file has a different one.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-spider-man/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-arm64.zip` for Apple silicon, `-macos-x86_64.zip` for Intel: unpack it and open the app; macOS asks you to allow it the first time |

2. The first screen asks for your disc image. Choose it once; the program remembers it.

   It needs a graphics card with Vulkan support.

Play with keyboard and mouse, a controller, or a touch screen. Every button can be changed under OPTIONS, Controls;
F11 switches full screen.

| | Keyboard and mouse | Controller (Xbox names) |
|---|---|---|
| Run, crawl | W A S D or arrow keys | Left stick or D-pad |
| Jump | Space | A |
| Punch, kick | Left, right mouse button | X, B |
| Web trap | Q | Y |
| Turn the camera | Mouse | Right stick |
| Impact webbing, web yank | Q with W, S | Y with up, down |
| Web dome, web spikes | Q with D, A | Y with right, left |
| Grab | Middle mouse button or G | Right stick click |
| Web swing; zip up a wall | Left Shift | Right trigger |
| Web zip | E | Right bumper |
| Aim web, held | Left Ctrl, aim with the mouse | Left bumper |
| Look at enemy; next target in Enter Electro | Tab | Left trigger |
| Pause | Esc, P | Start |
| Speed the game up, held | The key left of 1 | None until you set one |
| Quick save, quick load | F5, F9 | None until you set one |
| Options | OPTIONS in the pause menu | The same, or the guide button |
| Menus: confirm, back | Enter, Backspace | A, Y |

While Spider-Man runs, the web moves on a controller want the left stick to run and the D-pad for the direction.

## Known problems

In v0.5.3, the current release:

- Nobody has confirmed a full playthrough of this version yet, so something later in the game may still break. This is
  true of both games.
- Spider-Man can drop frames.
- The touch controls have been tried only on a PC, not on a real touch screen.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Something wrong? Press B in the game, or choose Report a problem in the menu. Write what is wrong and press Save. Then open the folder it
shows and attach `bug-report.zip` to a [new issue](https://github.com/SomeoneIsWorking/psx-spider-man/issues/new). After a crash, the port
packs such a report by itself at the next start, in the same `bug-reports` folder. Nothing is sent on its own. The zip holds
pictures of the game, the buttons pressed since the start and the memory card, and no copy of the game.

## Thanks

To crystalis on Quiver, TruePCgamer on GitHub and the players who report problems through RecompLauncher, for their reports.

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Credits

Button pictures by Kenney (www.kenney.nl). Button Icons and Controls by Zacksly (CC BY 3.0, https://zacksly.itch.io), made into a font.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the games, who hold all rights to them.

Built with AI assistance (Claude and other LLMs).
