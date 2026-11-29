# Ash Infinite Journey: PS2 Edition

**Original PlayStation 2-era 3D adventure prototype**  
Created by TJ Northeast.

This repository contains the early technical foundation for the project. Development is being done from an Android phone, with GitHub Actions providing the cloud build environment.

## Current starter files

- `src/main.c`: minimal PS2 screen test program
- `Makefile`: PS2SDK build configuration
- `.github/workflows/ps2-build.yml`: automated build workflow
- `docs/DEVELOPMENT.md`: development milestones and Android workflow

## First milestone

Compile a minimal PS2 homebrew ELF. After that, development can move to player movement, camera controls, an original low-poly test area, NPC interaction, and a basic battle prototype.

## Build status

The automated workflow is configured to attempt a build on pushes to `main`, pull requests, or manual dispatch. The first build still needs to run successfully before the project can be called build-tested.

See [Development Guide](docs/DEVELOPMENT.md).

## Project note

This is an unofficial personal fan-project concept. Pokémon and other third-party names, characters, creatures, music, and artwork belong to their respective rights holders. The prototype should use original placeholder content unless appropriate permissions are obtained.
