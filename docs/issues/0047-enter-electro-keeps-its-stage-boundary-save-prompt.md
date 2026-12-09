---
id: 47
title: "Enter Electro keeps its stage-boundary save prompt and has no Continue on the newest save"
status: open
symptom: Spider-Man 2 carries the same "save game progress ?" prompt and BASLUS-01378 card file as Spider-Man 1, and neither autosaves nor leads its menu with a selected Continue
tags: spiderman2,save
created: 2026-12-09
updated: 2026-12-09
---

# 0047 — Enter Electro keeps its stage-boundary save prompt

`SLUS_013.78` has the strings Spider-Man 1's prompt and card screens use (`save game progress ?` at file 0x8EB14,
`Continue not`, `save completed`, `bu00:BASLUS-01378` at 0x931CC), so it stops between stages the same way. G006
asks for the same autosave and Continue as Spider-Man 1 (`spider1::StageAutosave`).

Blocked: Enter Electro presents nothing past the Marvel logo (issue 0039) and has no warp (issue 0040), so the prompt
cannot be reached to trace its save path; nothing is planned from Spider-Man 1's addresses (AGENTS.md: no address or
behaviour inferred from lineage).
