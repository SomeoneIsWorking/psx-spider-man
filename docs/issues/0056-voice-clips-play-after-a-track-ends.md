---
id: 56
title: Unrelated voice clips play after a music or voice track ends
status: open
symptom: in play, voice clips are heard for events that did not happen, as if the music ran on into other clips
state_items: S002
tags: spiderman1,cd,xa,music,voice
created: 2026-12-22
updated: 2026-12-22
---

# 0056 — Unrelated voice clips play after a track ends

Reported in the running game 2026-12-18 (`~/.config/spiderman1/bug-reports/20261218-155322-*`, l1 rooftops, with state
and pad recording). The user suspected that the music position runs on into unrelated clips.

## Cause (from the code, the run is still to confirm it)
Music and voice are XA tracks that share channels: past a track's last sector the same channel holds the next clip.
`Sys_service` 0x8005E234 ends a track, once `Music_sector` reaches `Music_endSector`, with two libcd commands and no
Pause: CdlMute (0x0B), then CdlSeekP (0x16) to the sector at 0x800B4EDC. A real drive goes silent at the first and
stops reading at the second. psxport does neither: `StockLibcd::applyCommand` handles only ReadN/ReadS and Stop/Pause,
and `CdController::execCommand` only acknowledges Mute, Demute and the seeks. The read goes on, so the next clips play
until another `Music_play` 0x8002B8B4 (which sends Demute 0x0C, then ReadS).
