# The Spider-Man games' controls

What the player does, and why each action sits where it does on keyboard and mouse, controller and touch screen. The keys are
`game/runtime/controls.cpp`; every one can be changed in the port's menu (Options, Controls). One page for both games: Enter Electro runs on
the first game's engine with the same buttons, and differs only in L2. Sources: the published button lists
([SLUS-00875](https://psxdatacenter.com/games/U/S/SLUS-00875.html), [SLUS-01378](https://psxdatacenter.com/games/U/S/SLUS-01378.html))
and the executables (`external/spider-man-decomp/docs/notes/web-zip.md`, `web-moves.md`).

## From moment to moment

A 3D brawler that climbs. Spider-Man runs, swings and crawls over roofs and walls, and fights groups of thugs and a boss at the end of
a chapter. The camera follows him and the player turns it (`StickCamera`).

- **All the time:** run, jump, swing, and crawl on what he lands on.
- **In every fight:** punch and kick in strings, tie thugs up with web, jump out of the way.
- **Often:** a web move: impact webbing at a distance, the yank, the dome when surrounded, spikes before a string of punches. A zip
  up to a ceiling or a wall.
- **Now and then:** the aimed web, a grab and throw, pause.

| action | button | held or tapped | with what |
|---|---|---|---|
| Jump | Cross | tapped | running, before a swing or an air attack |
| Punch, Kick | Square, Circle | tapped, in strings | running, jumping |
| Web Trap | Triangle | tapped | |
| Grab | Square or Circle, and Triangle | together, then Punch or Kick | |
| Impact Webbing | Triangle and up | tapped | |
| Web Yank | Triangle and down | tapped; with left or right it throws to that side | |
| Web Dome | Triangle and right | held keeps the dome, Punch or Kick bursts it | |
| Web Spikes | Triangle and left | tapped | |
| Web Swing | R2 | tapped for each swing | running, jumping |
| Web Zip | R1 | tapped | a wall or ceiling he faces; the aimed web |
| Aim Web | L1 | held | the stick turns the view; Swing, Zip and the web moves go to the mark |
| Look at Enemy (first game) | L2 | held | |
| Next Target (Enter Electro) | L2 | tapped | the aimed web |
| Pause | Start | tapped | nothing |
| Confirm, Back | Cross, Triangle | tapped | menus |

## The web moves

The originals ask for the four web moves with a direction, and leave out the direction he is running in, so on the original pad the player
stops, or changes direction, first. That stays: **no move has a key or button of its own** (user, 2026-12-30). On a controller the d-pad
with Y also names a move while the left stick runs (`WebMoves`).

## The camera

The right stick, the mouse and a drag on the screen turn the view, at once, in play. While the player holds it nothing pulls it back; after a
second and a half untouched, with Spider-Man moving on, it goes back behind him as the game does it. Aiming, looking at an enemy (L2) and
the game's own scenes take it at once. Up and down stop short of straight above; on a wall the view stays on his side of it, on a ceiling
below it. Running goes where the view points, as in the game. While aiming, the right stick and the mouse turn the aimed view too.

## Keyboard and mouse

The mouse turns the camera (Mouse Look, its speed and directions are in the options).

| action | keys | why there |
|---|---|---|
| Move, crawl | W A S D, arrows | |
| Jump | Space | the thumb |
| Punch | left button, J | the two that are tapped in strings, side by side under two fingers |
| Kick | right button, K | |
| Web Trap | Q | beside W |
| Grab | middle button, G | one key for the two buttons |
| Web Swing | Left Shift | the little finger, for every swing, while W A S D steer |
| Web Zip | E | beside W and D |
| Aim Web | Left Ctrl | held with the little finger while W A S D turn the view |
| Look at Enemy, Next Target | Tab | |
| Confirm | Enter | Space confirms too: it is the same button. Both answer PRESS START |
| Back | Backspace | Q does it too |
| Pause | Esc, P | Esc also closes the pause menu, and goes back one step on its pages |
| Skip a movie or a still | Esc, Enter, Space | A, B or Start on a controller too; the corner names Enter while one begins |
| Speed Up | the key left of 1 | held; Tab, which other games have for it, is L2's action here |
| Quick Save, Quick Load | F5, F9 | where PC games have them; a save needs a level, a load works from the title too (plan 0065) |

J, K, L and I are where versions before had them.

## Controller

As on the original, which already is what a player expects today: A jumps, X punches, B kicks, Y is the web, the right trigger swings, the
right bumper zips, the left bumper aims, the left trigger is L2's action. Two things are new: a click of the right stick grabs, and
**the d-pad with Y is a web move while the left stick runs**. The right stick turns the camera.

## Touch screen

A stick stands where the left thumb lands. A drag beside the buttons turns the camera. The right thumb has **five
buttons**: Jump, the largest, in the corner; Punch and Kick beside it; Swing above it; Web beyond them. Pause is small, in the top right
corner, and the pause menu's OPTIONS leads to the port's menu.

- **A web move is the stick and Web**, the originals' own way: up is impact webbing, down the yank, right the dome, left the spikes. A
  phone has no room for four more buttons, and here the originals' rule helps: the direction he runs in does not count, so a push of the
  stick from standing picks the move and running on never does by accident.
- **Swing on a wall zips up it**, and Punch held with Web grabs, so neither needs a button.
- **In menus** only Confirm, Back and Pause show, where Jump and Swing are in play; the pause menu has no Back, since Pause closes it.
- **Off until the player adds them** (Move Touch Buttons): Web Zip and Aim Web. Aim stays on after a tap and
  goes off with the next, because the left thumb turns the view while the right one shoots.
- **Nothing covers the games' own display.** The health bar and web count stay in the top left corner, where no button is. The compass
  keeps its 4:3 place low on the right, with a clear gap to Punch and with Web above it, on a phone's wide screen. At 16:9 and 16:10
  Punch would reach that place, so there the compass moves in until it is clear of Punch.

## The games' own controller setup

CONTROLLER CONFIGURATION in both games moves jump, punch, kick and web between buttons. With it changed, "Punch" on the Controls page
would kick. So the games keep the stock buttons, the published lists above (`keepStockButtons`), and the Controls page is where buttons
are changed. A setup saved before goes back to the stock one.

## Not done

- Both games print PlayStation buttons in their training and help texts, on every device. The prompts of the menus do show the key or
  button that is set (`render::PromptIcons`).
- One touch button whose hold and drag picks the web move. The touch layer has no such button.
