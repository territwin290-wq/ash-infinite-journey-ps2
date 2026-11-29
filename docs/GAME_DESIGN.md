# Ash Infinite Journey PS2 Edition

Created by TJ Northeast.

## Vision
A PS2-era 3D adventure with a large connected world, a player-created trainer, exploration, creature collection, battles, quests, and optional online features. The game must remain playable offline.

## Core game systems
- Third-person trainer movement, running, camera control, and controller remapping.
- Character appearance, outfits, animation states, and a profile.
- A six-creature party, party management, followers, catching, training, evolution, and move learning.
- Turn-based battles with status effects, type advantages, move combinations, and AI opponents.
- Towns, routes, forests, caves, gyms, shops, NPC dialogue, quests, and story progression.
- Day/night, weather, simple NPC schedules, and world events.
- Memory-card save/load, settings, achievements, collectibles, and multiple save slots where practical.
- Accessibility options: text speed, camera sensitivity, vibration toggle, and difficulty settings.

## Online features, designed as optional modules
- Online identity/profile and player display name.
- Friend codes and presence.
- Player-to-player creature and item trading, with confirmation and anti-duplication checks.
- Friendly battles and ranked battle rules as a later feature.
- Co-op exploration and event lobbies as a later feature.
- Downloadable event data and news.
- Server-side validation for trades, battle results, and shared progression.
- Offline fallback for the complete single-player campaign.

## Development order
1. Verified PS2 toolchain and bootable ELF.
2. Controller input and a controllable trainer prototype.
3. Camera, movement states, collision, and a small test area.
4. Save/load and basic menus.
5. NPC interaction, quest flags, and battle prototype.
6. Party, creature data, inventory, and progression.
7. Expand the world in small testable areas.
8. Add network connection and account/profile protocol.
9. Add trading, then online battles, then co-op and events.

## Technical limits and safeguards
The PS2 has limited memory, CPU/GPU performance, storage, and network bandwidth. Keep models, textures, maps, and network messages compact. Use asynchronous networking and timeouts. Never require an online connection to load the offline campaign. Use original placeholder creatures and art until all necessary intellectual-property permissions are secured.
