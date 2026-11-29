# Ash Infinite Journey: Game Design Vision

Created by TJ Northeast.

## Overall concept
Ash Infinite Journey is planned as a large 3D adventure with exploration, trainer progression, creature companions, battles, quests, and an optional connected online world.

The project has two distinct scopes:

1. **PS2 Edition:** an early playable showcase inspired by the feeling of a promising early-console tech demo or reveal trailer. It proves the core idea with a compact world and carefully selected features.
2. **Modern editions:** the full intended experience for PlayStation 5, Xbox Series X|S, Nintendo Switch, and Nintendo Switch 2. These versions can expand the world, simulation, presentation, and online systems substantially.

The PS2 Edition is not expected to contain every feature planned for modern platforms. It is a foundation and proof of concept, not a hardware-equivalent port of the complete modern game.

## PS2 showcase scope
- Third-person trainer movement, running, camera control, and DualShock 2 support.
- A small but memorable village, nearby forest, and explorable path.
- One companion creature following the trainer.
- NPC dialogue and a few simple interactions.
- A basic battle demonstration.
- Simple menus, party display, and local saving.
- PS2-era low-poly visuals, compact textures, and efficient loading.

## Modern platform vision
Targets: PlayStation 5, Xbox Series X|S, Nintendo Switch, and Nintendo Switch 2.

- Larger connected regions with towns, routes, forests, caves, and story locations.
- More detailed environments, lighting, animation, effects, and presentation appropriate to each platform.
- Trainer creation, outfits, animations, progression, and personal spaces.
- A six-creature party, followers, catching, training, evolution, move learning, and deeper battle systems.
- Townsfolk with routines, shops, quests, families, jobs, schools, and world reactions where platform performance permits.
- Day/night cycles, weather, seasonal events, and persistent world changes.
- Expanded story content, collectibles, achievements, accessibility, and save systems.
- Optional online identity, friends, trading, battles, co-op exploration, and shared events.

## Online features, designed as optional modules
- Online identity/profile and player display name.
- Friend codes and presence.
- Player-to-player creature and item trading, with confirmation and anti-duplication checks.
- Friendly battles and ranked battle rules as later features.
- Co-op exploration and event lobbies as later features.
- Downloadable event data and news.
- Server-side validation for trades, battle results, and shared progression.
- Offline fallback for the complete single-player campaign.

## Development order
1. Verify the PS2 toolchain and build a real ELF.
2. Add controller input and a controllable trainer.
3. Add camera, movement states, collision, and a small test area.
4. Add local save/load, menus, NPC interaction, and a battle prototype.
5. Build the PS2 showcase slice with a companion and a compact environment.
6. Document shared game rules, creature data, story, and content formats.
7. Plan the modern edition in a suitable modern engine and target platform-specific performance.
8. Build online services as a separate optional layer.
9. Add trading, online battles, co-op, and events in tested stages.

## Architecture principle
The PS2 build and modern editions may use different rendering, input, memory, and platform layers. Reuse design, rules, data definitions, tools, and original assets where practical, but do not assume a PS2 executable or renderer can simply be carried over to PS5, Xbox, or Switch. Each platform needs its own implementation and performance testing.

## Technical limits and safeguards
The PS2 has limited memory, CPU/GPU performance, storage, and network bandwidth. Keep its prototype deliberately compact. Modern editions can support richer systems but still need platform-specific optimization. Network features must remain optional and fail gracefully so the offline campaign remains playable.

Use original placeholder creatures and art until all necessary intellectual-property permissions are secured. A commercial release using Pokémon or other third-party protected material requires the appropriate licenses.
