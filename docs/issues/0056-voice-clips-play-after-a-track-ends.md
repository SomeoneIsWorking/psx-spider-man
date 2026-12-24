---
id: 56
title: Unrelated voice clips play after a music or voice track ends
status: resolved
symptom: in play, voice clips are heard for events that did not happen, as if the music ran on into other clips
state_items: S002
tags: spiderman1,cd,xa,music,voice
created: 2026-12-22
updated: 2026-12-22
---

# 0056 — Unrelated voice clips play after a track ends

Reported in the running game 2026-12-18 (`~/.config/spiderman1/bug-reports/20261218-155322-*`, l1 rooftops, with state
and pad recording). The user suspected that the music position runs on into unrelated clips.

## Cause
Music and voice are XA tracks that share channels: past a track's last sector the same channel holds the next clip.
`Sys_service` 0x8005E234 ends a track, once `Music_sector` reaches `Music_endSector`, with two libcd commands and no
Pause: CdlMute (0x0B), then CdlSeekP (0x16) to the sector at 0x800B4EDC. A real drive goes silent at the first and
stops reading at the second. psxport does neither: `StockLibcd::applyCommand` handles only ReadN/ReadS and Stop/Pause,
and `CdController::execCommand` only acknowledges Mute, Demute and the seeks. The read goes on, so the next clips play
until another `Music_play` 0x8002B8B4 (which sends Demute 0x0C, then ReadS).

Confirmed by replaying the report's pad recording from boot: after Mute and Seek the read ran on from LBA 32516 past 33156.

## Fix
psxport issue 0242 makes Mute and Seek do what the drive does, and `CdInitialization` demutes as the drive's Init does.
The same replay now reads no audio sector after a track's Seek, and the captured sound keeps the wanted clip and loses
the unrelated ones.

The track at LBA 79439 is silent a few fields after it starts, at the title and at the level start, where the old build
played on. That is the game's own doing: a store watch shows the title step and the player object's removal
(0x80049BC0, `Music_stop`) set `Music_endSector` to the current sector.

## Checked against the released files, 2026-12-24

A player's report on v0.2.1 (launcher report 213231) names two faces of this defect: clips of later levels heard in earlier
ones, and the title music running on in the main menu. Every XA sector played was compared with the clip table of the
executable (starts at 0x80098044, lengths at 0x800980E4, 79 rows of 16 channels in the order of the disc):

- v0.2.1: Start on the title runs `Music_stop` (0x80165570), the game sends Mute and Seek, and the title track plays on in the
  menu, still running 32 s later. In `l1a3_t` (rows 3 and 4) a clip of row 5 is played.
- v0.3.0 and main: the menu is silent, and each clip in `l1a2_t` and `l1a3_t` ends with the one sector the drive reads before
  the game's Mute.
