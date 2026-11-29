# Development Guide

This project is being developed from an Android phone using GitHub in the browser and GitHub Actions for cloud builds.

## First milestone

1. Build a minimal PlayStation 2 homebrew ELF.
2. Confirm the GitHub Actions build completes.
3. Add a controllable third-person player and camera.
4. Create a small original test area.
5. Test the ELF in PCSX2 before preparing a disc image.

## Build

Every push to the `main` branch starts the PS2 Homebrew Build workflow. You can also start it manually from the repository's Actions tab.

When successful, download the artifact named `ash-infinite-journey-ps2-elf`.

## Important

An ELF is a homebrew executable, not a bootable retail PS2 disc image. ISO packaging and real-console loading will be handled after the first build works. Use PCSX2 for initial testing.

All characters, creatures, names, music, and artwork in the first prototype should be original placeholders until rights and permissions for any third-party intellectual property are resolved.
