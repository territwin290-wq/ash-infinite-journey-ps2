# Ash Infinite Journey: Game Design Vision

Created by TJ Northeast.

## Overall concept
Ash Infinite Journey is planned as a large 3D adventure with exploration, trainer progression, creature companions, battles, quests, and an optional connected online world.

The project has two distinct scopes:

1. **PS2 Edition:** an early playable showcase inspired by the feeling of a promising early-console tech demo or reveal trailer. It proves the core idea with a compact world and carefully selected features.
2. **Modern editions:** the full intended experience for PlayStation 5, Xbox Series X|S, Nintendo Switch, and Nintendo Switch 2. These versions can expand the world, simulation, presentation, and online systems substantially.

The PS2 Edition is not expected to contain every feature planned for modern platforms. It is a foundation and proof of concept, not a hardware-equivalent port of the complete modern game.

## Initial story and content timeline: Kanto through Hoenn

For the first planned story scope, begin at the start of the Pokémon anime and follow Ash's journey through the Hoenn era. This is the initial content boundary for the PS2 Edition's regional roster and story planning.

### Main anime journey
- **Kanto / Indigo League:** Ash's beginning, first companions, early rivals, Team Rocket, gyms, major locations, and the Indigo League.
- **Orange Islands:** the Orange Islands adventure, its island challenges, characters, and Orange League.
- **Johto:** the Johto journey, regional Pokémon, companions, rivals, gyms, and Johto League.
- **Hoenn:** the Hoenn journey, regional Pokémon, companions, rivals, gyms, and Hoenn League story.

### Movie adventures within this scope
Plan movie-inspired chapters or optional side adventures for the first seven theatrical films, with their characters, locations, legendary Pokémon, and story events placed at sensible points in the journey:
1. *Pokémon: The First Movie - Mewtwo Strikes Back*
2. *Pokémon the Movie 2000 - The Power of One*
3. *Pokémon 3: The Movie - Spell of the Unown*
4. *Pokémon 4Ever - Celebi: Voice of the Forest*
5. *Pokémon Heroes: Latios and Latias*
6. *Jirachi: Wish Maker*
7. *Destiny Deoxys*

Movie content can be presented as optional episodes, special destinations, or integrated story chapters so the main anime journey remains coherent. The exact placement and continuity will be mapped during detailed story planning.

### Content planning rules
- Build a regional checklist for Pokémon, characters, towns, routes, gyms, villains, landmarks, and major story moments.
- Track each item as **core**, **condensed**, **optional movie content**, **stretch goal**, or **deferred**.
- Aim for broad regional coverage, but condense maps and use selective loading to fit PS2 memory, disc capacity, and performance limits.
- Treat full episode-by-episode recreation and every character/location as stretch goals, not guaranteed scope.
- Later anime eras and regions beyond Hoenn are outside this initial story boundary unless deliberately added in a future expansion.

## PS2 showcase scope
- Third-person trainer movement, running, camera control, and DualShock 2 support.
- A small but memorable village, nearby forest, and explorable path.
- One companion creature following the trainer.
- NPC dialogue and a few simple interactions.
- A basic battle demonstration.
- Simple menus, party display, and local saving.
- PS2-era low-poly visuals, compact textures, and efficient loading.

## PS2 regional coverage ambition

The PS2 Edition should aim to represent as many Pokémon regions as the hardware and development budget can reasonably support. Regional coverage is a core design goal, not something reserved only for the modern editions.

- Include Pokémon associated with each represented region, with regional rosters and encounters organized by location.
- Bring in recognizable characters, rivals, companions, leaders, villains, and other supporting characters where feasible.
- Include signature towns, routes, landmarks, caves, forests, facilities, and other memorable places.
- Use compact regional hubs, condensed routes, connected sub-areas, interiors, and selective loading to make a broad world fit within PS2 memory and disc constraints.
- Prioritize meaningful regional story moments and activities rather than attempting to reproduce every location at full scale.
- Keep a documented content list showing what is included, condensed, planned, or cut as technical limits become clear.

The goal is the broadest coherent PS2 adventure we can build. Exact full Pokédex coverage, every character, and every location are stretch goals until memory, storage, performance, licensing, and development tests prove they are achievable. The modern editions can expand these regions into much larger, more detailed worlds.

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
