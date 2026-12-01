# QUANTUM ANGEL Dual Boot

This work is kept separate from the existing game systems.

## 1. Ash: Infinite Journey startup

The game now calls the shared `quantum_angel_boot()` sequence immediately after initializing the PS2 debug display and before loading save data. This gives the game its own opening identity without changing the save format or world logic.

## 2. Standalone ARMSX2 test

The `boot/` folder builds a separate `quantum-angel-boot.elf` using the same animation code. Build it from the PS2SDK environment with:

```sh
cd boot
make
```

Load `quantum-angel-boot.elf` from the ARMSX2 game library. This standalone test ends on a completion screen. It does not chain-load another ELF; the user launches Ash: Infinite Journey separately from the library. The integrated game build is the version that automatically continues from the animation into the game.

## 3. Future QUANTUM ANGEL system startup

The future console startup is a separate presentation target, not a PS2 ELF. It will reuse the sequence and brand timing, then add full-colour Aurora lighting, a high-resolution galaxy simulation, the white winged infinity emblem, halo, subtle maple-leaf detail, and an optional startup sound. The PS2 prototype remains deliberately lightweight and ASCII-safe until its GS graphics pass is implemented.

## Sequence

1. A single pulsing point appears.
2. The point accelerates into a starburst.
3. A spiral galaxy forms.
4. The QUANTUM ANGEL identity is revealed.
5. The tagline appears: **INFINITE WORLDS. ONE SYSTEM.**
6. The game continues, or the standalone test waits for the user to launch the game.

## Important ARMSX2 note

ARMSX2 supports loading PS2 ELF homebrew. An ELF is a launchable PS2 program, not an emulator-wide replacement for the PS2 BIOS animation. The standalone ELF is therefore a selectable boot experience; it does not replace ARMSX2's own app splash or the console BIOS.
