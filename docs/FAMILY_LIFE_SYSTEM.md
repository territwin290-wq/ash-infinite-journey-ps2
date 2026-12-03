# Family Life and Generational Legacy

Created by TJ Northeast.

## Design goal

Ash Infinite Journey includes an optional, Harvest Moon-inspired life-simulation path alongside the Pokémon adventure. Players can build a home, form adult relationships, marry, raise children, and contribute to a community across multiple generations. This is an additional way to live in the world, never a requirement for completing the main Pokémon story.

This document describes the long-term design. It is not a claim that marriage, pregnancy, children, or generational gameplay are already implemented in the current PS2 prototype.

## Player life path

- The player can continue travelling as a trainer, settle in a town, or combine both lifestyles.
- Adult life milestones are available through story progression and clear character-age rules. Romance and marriage are limited to eligible adult characters.
- Relationship paths are optional, respectful, and based on mutual interest. NPCs can accept, decline, or choose friendship without punishment.
- The game supports different family stories, including marriage, adoption, guardianship, and other family-building paths appropriate to the setting.
- No relationship, wedding, or family choice locks the player out of gyms, exploration, careers, or the main story.

## Meeting people and building relationships

NPCs have identities, personalities, interests, occupations, schedules, friendships, family connections, and memories. Relationships grow through meaningful interactions rather than repetitive gift grinding.

Possible activities include:
- Conversations that remember important shared events.
- Helping with work, community projects, and personal quests.
- Attending festivals, classes, markets, and seasonal events.
- Sharing meals, hobbies, art, music, outdoor activities, and Pokémon care.
- Giving thoughtful gifts that reflect the recipient's known preferences.

Relationship status should be communicated clearly. NPCs retain agency, personal boundaries, and independent goals.

## Engagement and marriage

- Eligible adult characters can develop a mutually chosen romantic relationship.
- A proposal is an optional milestone, not a forced dialogue outcome.
- The player can plan a wedding with ceremony style, clothing, guests, location, music, food, and decorations.
- Weddings can take place in community venues, gardens, beaches, churches or chapels, and other suitable locations. Religious ceremonies are optional; secular ceremonies are equally supported.
- After marriage, partners may share a home while keeping their own interests, work, friendships, and routines.
- Marriage does not remove the partner's personality or turn them into a passive follower.

## Children and parenting

Families can welcome children through optional family-building paths, including adoption and other age-appropriate story options. The game should avoid graphic or explicit depictions of conception or childbirth.

Children grow through distinct stages:
1. Baby and early care.
2. Toddler exploration and first words.
3. Childhood, school, friendships, hobbies, and play.
4. Teen years, greater independence, interests, and personal goals.
5. Adulthood, careers, relationships, and the option to begin a new generation.

Parenting activities can include:
- Reading, teaching, helping with schoolwork, and encouraging curiosity.
- Preparing meals, celebrating birthdays, and sharing family traditions.
- Playing games, making art, gardening, fishing, and exploring safely.
- Introducing children to Pokémon care with age-appropriate responsibilities and supervision.
- Supporting each child's interests without forcing a predetermined personality or career.

Children should have distinct names, appearances, temperaments, preferences, memories, friendships, and development. Their traits are shaped by a blend of personality, experiences, family environment, and player support, not by a single morality score.

## Family home and everyday routines

- Partners and children can live in a player-built or selected home.
- Rooms can support family activities: bedrooms, kitchen, living room, study, playroom, garden, workshop, and Pokémon rest areas.
- Household members follow schedules, perform suitable activities, interact with one another, and respond to weather, seasons, festivals, and important events.
- The player can decorate bedrooms and shared spaces, prepare meals, maintain the garden, and organize family outings.
- Family members can visit shops, school, parks, community facilities, and relatives according to their routines.
- Home upgrades should support a growing household, including additional bedrooms, accessible layouts, storage, and outdoor play space.

## Schools, learning, and growing up

Children can attend local schools with age-appropriate lessons inspired by real-world curricula: mathematics, language arts, science, geography, history, arts, physical education, and technology. Pokémon ecology and regional studies can be included as setting-specific subjects.

School life can include classmates, teachers, clubs, projects, field trips, friendships, and individual strengths. The system should be inclusive and should not make academic grades the sole measure of a child's worth or future.

## Pokémon and family life

Pokémon are part of the household and community, not disposable childcare devices.

- Pikachu remains the player's permanent companion in the Ash campaign, regardless of which Pokémon is selected as the battle lead.
- Other owned Pokémon can follow, rest at home, play in suitable spaces, and develop individual bonds.
- Family members can form their own friendships with household Pokémon through respectful, supervised interactions.
- Pokémon can help with suitable farm and household tasks according to their abilities, comfort, and welfare.
- Children should never be placed in dangerous battle situations. Any Pokémon training or field activity involving children is age-appropriate and supervised.

## Generational legacy

When a child reaches adulthood, the player can optionally:
- Continue the original character's life.
- Switch control to an adult child while preserving the family's shared history.
- Follow a new generation while the previous generation continues as NPCs.
- Maintain a family home, farm, business, or settlement across generations.

A family chronicle can record milestones such as weddings, birthdays, school achievements, journeys, community projects, home construction, and important Pokémon friendships. Players can review the family tree and choose which memories are saved in detail.

## Community and town simulation

Family life connects to the wider living-world simulation:
- Schools, parks, markets, clinics, libraries, places of worship, and community halls support residents.
- NPC families have homes, jobs, routines, relationships, and changing needs.
- Players can help build or improve neighbourhoods and invite residents to settle there.
- Festivals, seasonal events, and community projects can reflect the growth of a town.
- Residents should continue their routines when the player is away, within the simulation limits of each platform.

## Player choice, inclusion, and safeguards

- Family simulation is optional and can be disabled or simplified.
- Romance is restricted to eligible adult characters; children are never part of romance systems.
- Relationships require mutual consent and respect boundaries. Rejection is a valid outcome.
- Family structures should support varied stories and avoid treating one family arrangement as the only correct one.
- Religious and non-religious ceremonies and community spaces are both valid options.
- Children are represented in non-explicit, age-appropriate ways. No graphic pregnancy, childbirth, or sexual content is depicted.
- Players can choose whether children grow in real time, on an accelerated schedule, or through milestone-based chapters.
- Provide controls for family privacy, household visitors, and which memories are recorded.

## Platform roadmap

### GBA-style foundation

The first 2D foundation should establish reusable data concepts rather than attempting the entire life simulation immediately:
- NPC identity, age band, schedule, relationship, and home-location records.
- Household membership and a simple family tree data model.
- Relationship milestones and optional event flags.
- A small number of authored family and community interactions.
- Save-versioning and migration tests before adding long-lived family records.

### PS2 prototype

The PS2 edition can demonstrate compact authored interactions, home and community locations, and persistent milestone records. Its memory, save space, CPU, and current text-mode presentation mean the full generational simulation is a later target, not a promise for the initial build.

### Modern editions

Modern platforms can expand the system with more residents, detailed home interiors, family schedules, child development, school activities, town simulation, generational character switching, and richer animation. Simulation detail should scale to platform performance and remain playable offline.

## Relationship to the main adventure

The family-life path must coexist with the Pokémon journey. Players can keep travelling, return home between chapters, bring companions on suitable trips, and continue the main story after major family milestones. The game should never imply that marriage or parenthood is required for a complete or successful life.
