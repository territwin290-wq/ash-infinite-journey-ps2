# Ash Infinite Journey: PS2 Prototype

**Created by TJ Northeast**

This repository contains the first playable technology showcase for the larger Ash Infinite Journey vision. The PS2 Edition is a deliberately compact, retro-era prototype that establishes the world, core gameplay, characters, and atmosphere before the project expands to modern platforms.

## Long-term platform vision
- PlayStation 5
- Xbox Series X and Series S
- Nintendo Switch
- Nintendo Switch 2

The modern editions are intended to become the full-scale experience, with larger regions, richer visuals, expanded world simulation, deeper progression, and optional online multiplayer. The PS2 prototype is a foundation and proof of concept, not a promise that every modern feature will fit on original PS2 hardware.

## PS2 regional coverage ambition

The PS2 Edition will aim to include as many regions as practical, with Pokémon associated with those regions, recognizable characters, and memorable locations. To fit the hardware, regions may use compact hubs, condensed routes, connected sub-areas, interiors, and selective loading. The target is broad regional variety and a coherent adventure, not a promise that every map, character, or Pokédex entry can fit at full scale. We will track included, condensed, planned, and technically out-of-scope content as development progresses.

## Initial story scope: Kanto through Hoenn

The first content plan follows Ash from the beginning of the anime through the Hoenn era: Kanto / Indigo League, the Orange Islands, Johto, and Hoenn. It also plans movie-inspired chapters or side adventures for the first seven films, from *Mewtwo Strikes Back* through *Destiny Deoxys*. Detailed movie placement and the exact regional content list will be planned separately. Later anime eras and regions beyond Hoenn are outside this initial scope unless added as a future expansion.

## Game startup identity

The opening sequence begins with the QUANTUM ANGEL identity after the PS2 BIOS transfers control to the game: one pulsing point accelerates, gathers stars into a galaxy, then resolves into the infinity, wings, and halo logo before the Ash Infinite Journey cinematic. A normal PS2 game cannot replace the PlayStation BIOS boot logo shown before the game starts; compatible emulators may have a BIOS-intro skip option. The current PS2 build uses a text-mode animation prototype. Final logo artwork, graphical effects, and audio remain future presentation work.

## Prototype milestones
1. **Toolchain and build:** verified PS2 SDK workflow and non-empty ELF artifact.
2. **Controller and village blockout:** DualShock 2 movement, sprinting, map boundaries, collision, and landmark interaction.
3. **Story interactions:** village neighbour choice with a persistent consequence, authored friendship/comedy/Lucy scene prototypes, and local event memory.
4. **Battle foundation:** first turn-based wild encounter with attack, opponent response, retreat, and saved battle statistics.
5. **Independent achievements:** separate memory-card achievement archive, hidden/milestone flags, and an explorable home Achievement Room prototype.
6. **Recovery and home services:** village home interaction fixed; a Pokémon Center landmark restores battle HP.
7. **Starter party and capture loop:** Pikachu starter, six-slot party, five capture capsules, three basic wild encounter species, weaken-and-capture battle action, and separate party memory-card record.
8. **Party management:** L1 opens the six-slot party list; Square selects, Circle moves a Pokémon into the lead slot, and Triangle closes. The order is saved separately.
9. **Next development milestone:** per-Pokémon stats and moves, party switching in battle, storage boxes and supply shop, then a connected Route 1 / forest area and a short Kanto story chapter.

These are incremental prototypes, not claims of a finished commercial game. The current interface is text-mode; final 3D visuals, animation, audio, expanded Pokémon data, and original hardware/emulator playtesting remain outstanding.

### GBA-inspired overworld graphics foundation

The overworld renderer now uses a 16×16 logical tile grid enlarged 2× for crisp, handheld-era pixel art on the PS2 display. The first visual pass adds palette-limited ground clusters, animated water ripples, moving grass details, and a two-frame footstep accent for the trainer. The existing scrolling Kanto map, follower Pokémon, seasonal scenery, buildings, and battle systems remain in place.

This is a GBA-inspired rendering foundation rather than a complete Game Boy Advance port. The next visual milestones are dedicated 16×16 tilesets, fuller walking animations for Ash and followers, expanded interiors, and a larger town scene built from reusable tile maps. The original opening cinematic remains separate and unchanged.

### Overworld visual pass and forest harvests

The PS2 renderer now has a first visual-detail pass for the overworld: extra species-specific highlights and markings on roaming and following Pokémon, more distinctive town-resident clothing and accessories, and additional roof, timber, window and flower-box details on buildings. These remain native PlayStation 2 GS rectangle sprites, keeping the art lightweight for the prototype rather than requiring large texture packs or 3D models.

The Viridian Forest now contains five additional harvestable berry trees alongside the original berry bush. Their fruit clusters are visible in the world, they block movement like other trees, and interacting beside one gathers three berries that are saved to the supply inventory.

## Modern-edition ambitions
- Larger connected regions, towns, routes, caves, and story areas.
- Character creation, outfits, trainer progression, and companions.
- Creature collection, party management, battles, training, and evolution.
- Dynamic weather, day/night, NPC routines, quests, and world events.
- Optional online profiles, friends, trading, battles, co-op, and events.
- Offline-first single-player campaign and local save support.

## Development status

The latest confirmed successful package is the video-only PS2 ISO from the earlier build. The MPEG-2 video and raw PCM audio integration is committed, but its combined build has not yet completed: recent GitHub Actions runs are ending with `startup_failure` before any job is created. The audio-enabled ISO is therefore **not yet verified**. The workflow includes a manual `workflow_dispatch` trigger as well as automatic builds on pushes to `main`.

The cloud build workflow is being corrected and validated. A successful workflow must produce a non-empty PS2 ELF before an artifact is considered available. See [Development Guide](docs/DEVELOPMENT.md), [Game Design](docs/GAME_DESIGN.md), and [Online Architecture](docs/ONLINE_ARCHITECTURE.md).

## Important project note
This is an unofficial personal fan-project concept. Pokémon and other third-party names, characters, creatures, music, and artwork belong to their respective rights holders. The prototype should use original placeholder content unless appropriate permissions are obtained. A commercial release using third-party intellectual property would require the relevant licenses.


### Connected Kanto opening route
The PS2 blockout now connects **Pallet Town → Route 1 → Viridian City → Route 2 → Viridian Forest**, with southbound return travel and a separate versioned world-location memory-card record. Viridian City is a full stop in the sequence, with Center, Mart, Gym, plaza and home landmarks. These are compact text-map prototypes; full 3D environments, route trainers, shop inventory, Gym challenge and emulator/console testing remain future work.


### Anime-era Pokédex and regional map continuity
The PS2 prototype now includes a Kanto Pokédex screen on R2, with separate seen/caught records, a Kanto model identifier, persistent AIJ_DEX.DAT data, and correct National Dex numbers/order for seven Kanto sample entries. Route 1, Route 2 and Viridian Forest now use different encounter tables, including a rare forest Pikachu. The design now specifies later regional model/data upgrades, preserving old records, anime-accurate canonical route geography, and local map changes driven by player choices. Only the Kanto sample Pokédex is implemented so far; later regional devices and full anime map verification remain future work.


### Individual move PP and recovery

Move PP is now tracked separately for every party Pokémon and stored in the versioned `AIJ_MOVES.DAT` memory-card file. PP follows a Pokémon through party rearrangement and battle lead switching, new captures start with full PP, and the Pokémon Center restores the whole party. Records are matched by stable individual Pokémon ID rather than species or party slot. This code is committed but still awaits a successful PS2 build and emulator test.

### Individual Pokémon HP and recovery

Each party member now has an independent HP value saved in the versioned `AIJ_HP.DAT` memory-card file. HP follows the Pokémon through battle switching and party reordering, incoming damage and potion healing are saved, fainted partners cannot be switched into battle, newly caught partners start healthy, and the Pokémon Center restores the whole party. HP records are matched by stable individual Pokémon ID. This implementation is committed but still awaits a successful PS2 build and ARMSX2 test.

### Individual Pokémon experience and leveling

The active party lead now earns experience for defeating wild Pokémon and route trainers. Each Pokémon has its own level and experience total, capped at level 100, and progress is saved in the versioned `AIJ_LEVEL.DAT` memory-card file using stable individual Pokémon IDs. New captures and recruited partners begin at level 1; the opening Pikachu and existing party members default to level 5 when no level record exists. The experience threshold is 100 times the current level. Level-ups add 2 maximum HP per level and gradually increase attack damage, with the active partner's level shown in the battle HUD. Level-up feedback appears after a victory. Only the active lead currently receives battle experience; shared party experience, evolution, species growth curves, and a full stat system remain future work.

This feature is committed but not yet compiler-verified or tested in ARMSX2 because GitHub Actions is still failing before its build job starts.

### Species-specific battle prototype
The PS2 battle loop now uses species-specific prototype HP and attack values, supports Pikachu's Thunder Shock on Cross, basic attacks on Square, and L1 party-lead switching during an encounter. Pokémon Center healing uses the active species' maximum HP. These are early battle values, not the final type/PP/status/experience system. Trainer battles and route-specific trainer teams remain upcoming work.


### First route trainer encounter
Route 1 now has a trainer marker that starts a Pidgey trainer battle. Trainer-owned Pokémon cannot be captured, and the encounter uses the same species-specific battle stats, moves, and party switching as wild battles. This is a repeatable prototype trainer; named teams, persistent defeat flags, rewards, and additional anime-placed trainers remain future work.


### Everyday shopping and Poké Mart economy
Viridian City's Poké Mart now opens a shopping screen with a persistent wallet and inventory saved in `AIJ_SHOP.DAT`. The initial shelf offers Poké Balls, Potions, Antidotes, travel food packs, hygiene essentials, and home supply crates. Square browses, Cross purchases one item, and Triangle exits. Poké Balls synchronize with the party save. Other supplies are currently tracked as inventory counts; using them and operating groceries, clothing stores, furniture shops, and malls are future milestones.


### Crafting and cooking foundation
The Viridian Poké Mart now includes a first recipe-book prototype. Players can craft Potions, Antidotes, travel food packs, Poké Balls, home supply crates, and hygiene kits from gathered ingredients. Battle victories award small amounts of money and materials; forest encounters add wood and mushrooms, while bug encounters can yield herbs. Materials and recipes persist in the versioned shop save, with older shop saves preserved through migration.

This is the first small PS2 implementation of a much broader design: cooking, medicine, clothing, furniture, construction materials, tools, Pokémon care goods, and other everyday items will use recipes, ingredients, and appropriate workstations. Direct item use, meal effects, and actual furniture placement are not implemented yet.


### Real-time battle and tactical-command prototype
The battle loop now includes timed opponent actions instead of making every attack immediately trigger a counterattack. Directional input can trigger a dodge, and a compact strategy selector prototypes Flank, Countershield, Intimidate, Comedy Distraction, and Spin Dodge commands. Flank currently adds a follow-up damage bonus; defensive and distraction commands affect the next timed opponent action. This is an early gameplay foundation, not yet a full real-time 3D battle engine with visible pathfinding, animation, or editable multi-step combo scripts.

The long-term battle design includes positioning behind opponents, feints, move chains, environmental tactics, partner assists, countershields, and personality-aware improvisation. Microphone input is not implemented in the PS2 build. It is planned as an optional platform-specific feature, with controller and text commands always available.


### Free-roam conversations with NPCs and Pokemon
The PS2 prototype now has a basic conversation menu outside battle. Triangle opens a conversation with the lead Pokemon; at Viridian City's plaza, Circle starts a conversation with a local resident. Square cycles four topics, Cross selects a response, and Triangle closes the menu. Partner topics include kindness, checking how the Pokemon feels, sharing a travel snack, and practising together. Sharing a snack consumes a food pack, and partner conversations update the existing friendship-memory save value. NPC topics cover greetings, local information, travel advice, and community needs.

This is an authored text-menu foundation, not natural-language AI or microphone support. Context-aware dialogue, a larger NPC roster, wild-Pokemon approach behaviour, richer individual memories, and optional spoken conversations remain planned work.

Wild Pokemon can also be approached outside battle: stand in tall grass and press Square to observe, speak gently, offer a berry, or leave them in peace. Circle continues to start a battle encounter. Berry offerings consume one gathered berry. Partner Pokemon have initial species-specific reactions for Pikachu, Pidgey and Rattata; broader personality and memory systems are still planned.


### Pokemon personality, bond and memory prototype
A separate versioned `AIJ_BOND.DAT` save now tracks a bond score and compact conversation-memory flags for each party slot, plus species-level trust for wild Pokemon. Respectful conversation raises trust gradually; offering a berry gives a larger increase and consumes the berry. The current lead Pokemon also gains bond from conversations, and the screen shows a starter temperament label such as Bold and loyal or Alert and curious.

This is an early foundation: temperament labels are authored by species, and wild trust is currently shared by species rather than saved for each individual wild Pokemon. Distinct likes, dislikes, fears, favourite foods, deeper event memories, and identity-safe tracking through party rearrangement remain future work.


### Pokémon preferences and mood reactions
The conversation panel now displays a species-authored favourite food or comfort preference, a preferred activity, temperament, and a simple mood band based on bond or wild trust. Kind partner conversations and shared snacks raise bond and record topic memories. Calm wild interactions and berry offerings raise species-level wild trust, with berries consumed from inventory. This is an early prototype: preferences are descriptive rather than a complete hunger/emotion simulation, and wild trust is not yet tracked per individual.


### Pokémon event memories
Partner Pokémon now record compact memories of shared milestones: winning a battle, becoming the active party lead, sharing a travel snack, and facing a difficult moment together. Battle victories add a small bond increase. Party reorder and battle lead rotation carry bond and memory data with the Pokémon, and newly caught partners start with a fresh record. This is still a prototype: duplicate Pokémon of the same species need stable individual IDs before the game can support complete independent life histories.


### Stable individual Pokémon IDs
Each party Pokémon now receives a unique persistent identity, even when two share the same species. IDs are saved, assigned to new captures, preserved through party rearrangement and battle lead rotation, and displayed with a personality variation in partner conversations. Existing version 1 party saves migrate to the new format while retaining their roster and capture-ball count. This is the foundation for future nicknames and truly independent histories; the bond save still needs a later identity-keyed upgrade for full duplicate-species separation.


### Identity-keyed Pokémon memories
The `AIJ_BOND.DAT` save is now version 2. Bond scores and event-memory flags are keyed by each Pokémon's stable individual ID, not its species or current party position. This allows duplicate species to maintain separate histories, and the records follow Pokémon through party rearrangement and battle lead changes. Existing version 1 bond saves are migrated against the saved party roster with validation. Wild-Pokémon trust remains species-level, and identity records currently cover the active party rather than a full PC/storage collection.

### Opening cinematic and live title menu

Startup now presents a four-step text cinematic, followed by an animated title screen with New Journey, Continue Journey, and Options. Cross/Start advances the opening, Triangle skips it, and the title menu uses the D-pad and Cross/Start. Starting a new journey resets the active campaign to Pallet Town while preserving the separate achievement archive. The current PS2 presentation is text-mode with simple animated title decoration; 3D cinematics, music, voice acting, and full options are future work.


### Battle input refinement
Directional dodge commands are now edge-triggered: a dodge is issued when a D-pad direction is newly pressed, rather than repeatedly while a direction is held. This prevents idle battle frames from accidentally issuing dodge commands and makes the timed opponent-action window easier to read.

### Region-aware field objectives
The PS2 exploration HUD now gives a short field objective for each connected Kanto area: help the neighbour in Pallet Town, meet the Route 1 trainer, visit Viridian City's Center and Mart, explore Route 2, and discover Pokemon in Viridian Forest. The map legend also identifies the Route 1 trainer marker. These prompts guide exploration without forcing a single order for optional encounters.

### First Route 1 trainer milestone
Defeating the Route 1 trainer now unlocks a persistent profile achievement, **First Route Victory**. It is stored in the separate `AIJ_ACH.DAT` archive, so it survives starting a new journey. The achievement archive now tracks six milestones and calculates its percentage against that total. Trainer victories also continue to award the existing trainer reward and crafting material. This is a first milestone, not a complete trainer roster or rival system.


### Route 2 trainer encounter
Route 2 now includes a second trainer challenge. The nearby trainer fields a Rattata, while the Route 1 trainer fields a Pidgey. The battle HUD distinguishes trainer challenges from wild encounters, and the Route 2 field objective points the player toward this encounter. Both trainer battles use the existing no-capture rule and trainer reward loop. More trainers, individual trainer identities, rematches, and richer team lineups remain planned.


### Route trainer personalities and rematches
- Route 1's bird-catcher and Route 2's youngster have distinct challenge dialogue and post-battle reactions.
- Each trainer has a separate memory-card win counter in `AIJ_TRAINERS.DAT`.
- Their first rematches use different partners: Route 1 brings Caterpie after its first defeat; Route 2 brings Weedle.
- Later rematches return to their original partner for this compact PS2 prototype. More complete teams, trainer schedules, portraits and voiced dialogue remain future work.


### Forest flower clearings and berry varieties

The Viridian Forest blockout now includes six small flower patches placed in quieter clearings. They add pink, gold and blue blooms, remain walkable, and can be inspected for a short environmental description. Wild Pokemon can cross the flower tiles. Fruit trees also use three distinct fruit-colour palettes, visually suggesting different berry varieties while keeping the current shared berry inventory and save format unchanged. These are visual/environmental variety cues; separate berry item types are not implemented yet.
