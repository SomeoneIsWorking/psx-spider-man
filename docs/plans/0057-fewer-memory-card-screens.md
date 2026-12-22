---
id: 57
title: Saves without the memory card, in both titles
status: in-progress
created: 2026-12-22
---

# 0057 — Saves without the memory card, in both titles

Asked for 2026-12-22 for every port; the rules are psxport `docs/plans/0245-fewer-memory-card-screens.md`. Starts after the
logged reports (0054, 0055, 0056).

Already done: no save question between stages, an autosave with an icon there, and a title menu that opens on CONTINUE
with the newest save (0046, 0047, `spider::StageAutosave`).

## What the titles can show
Read from both executables' text and the shell notes (decomp `docs/notes/saving.md`); which of them appear in play is
still to be watched. Both titles have the same set; Enter Electro adds "now loading".

| screen or message | reached from | decision |
|---|---|---|
| main menu page "memory card", "please select to load or save game data" | main menu | a page about saved games |
| "checking memory card" | opening a list | not shown |
| "please insert a memory card in memory card slot 1 or press any" button | opening a list with no card | cannot happen here; not shown |
| "the memory card in memory card slot 1 is unformatted", "do you want to format it ?", "formatting memory card", "format completed" | opening a list on a blank card | formatted without asking; not shown |
| "format failed !" | the same | a real failure: could not prepare the saves |
| "your memory card in memory card slot 1 is full", "at least 1 free block or delete", "internal memory card manager" | saving | a real failure, in words about saves |
| "memory card contains no spider-man game save." | the load list | no saved games yet |
| "okay to overwrite previously saved game in this save slot ?" | saving over a save | stays |
| "now saving data", "save completed", "load successful" | saving, loading | stay |
| "memory card failed !", "try again or insert a new memory card", "error reading from memory card." | a failed read or write | a real failure: could not save, or could not read the saves |
| "insert controller into" port 1 | no pad | says what a PC player does |

## How the text is reached
Every message is an entry of one table of string pointers, 0x80097760 in Spider-Man 1 and in Enter Electro the table whose
card entries run 0x800A383C..0x800A3B60. The shell indexes it, so a new wording is a change of a table entry, and "MEMORY
CARD" in the main menu is one too.

## Built
`spider::rewordSaves` (`game/runtime/save_wording.*`) rewrites the texts in place before the program starts, so a new
wording is no longer than the old one. The main menu item reads "saved game", its page "saved games", and the failures
speak of saves. "Checking", "do not remove" and the rest of the full-card advice are blank. psxport formats a blank card
image when it opens it and always reports one inserted, so the format question and the missing card do not appear.

## Seen, 2026-12-22
Both titles: the menu item, the page "saved games", and the load list with no save ("there are no saved games yet"). In
Enter Electro also the list with a save. No screen asks about a card.

## Left
- The turning model beside the menu item is still a memory card.
- Saving by hand from the list has not been walked in either title.
