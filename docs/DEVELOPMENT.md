# Development Guide

This project is being developed from an Android phone using GitHub in the browser and GitHub Actions for cloud builds.

## What this repository is
This repository is for the **PS2 prototype/showcase**, not the complete modern game. The prototype is intended to establish the core world, trainer controls, companion, NPC interaction, battle feel, and atmosphere in a compact PS2-era presentation.

The long-term game vision targets PlayStation 5, Xbox Series X|S, Nintendo Switch, and Nintendo Switch 2. Those editions will need a modern engine/platform layer and substantially expanded production. Shared design documents, gameplay rules, data definitions, and original assets may be reused where practical, but the PS2 executable itself is not a modern-console port.

## First milestones
1. Build a real, non-empty PlayStation 2 homebrew ELF.
2. Confirm the GitHub Actions build completes with the artifact check passing.
3. Add DualShock 2 input and a controllable third-person trainer.
4. Add a camera, collision, and a compact village/forest test area.
5. Add a companion, NPC interaction, one battle, and local save/load.
6. Package and test a playable showcase.

## Build
Every push to the `main` branch starts the PS2 Homebrew Build workflow. You can also start it manually from the repository's Actions tab.

When successful, download the artifact named `ash-infinite-journey-ps2-elf`.

## Testing
An ELF is a homebrew executable, not a bootable retail PS2 disc image. ISO packaging and real-console loading will be handled after the first build works. Use PCSX2 for initial testing. Actual PS2 hardware testing requires a compatible homebrew loading method.

## Online and modern editions
The PS2 prototype will prioritize offline play. Network experiments are optional and will be limited by original hardware and compatible networking support. The modern editions are the intended home for the larger online feature set, including profiles, friends, trading, online battles, co-op, and events. See [Online Architecture](ONLINE_ARCHITECTURE.md).

All characters, creatures, names, music, and artwork in the first prototype should be original placeholders until rights and permissions for any third-party intellectual property are resolved.
