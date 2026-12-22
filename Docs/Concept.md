# Lastwatch

## Current design brief

Build a first-person Unreal Engine 5 shooter RPG in a painterly frontier shaped by the collision of Earth with a second reality. Magic came across with the invaders. Give players a reason to preserve it as they reclaim Earth. Twenty years after the collision is the current framing for the playtest. Dates, names, narrative paths and the ending remain provisional.

Mercy should be a community that can be saved through preparation, practical knowledge and personal loyalties. A bright and lived-in day gives way to a night when noise, movement and the condition of each gate matter. The first act covers Bracken Ferry, the road to Mercy, the watch, the three relics and the decision about the well. Players can investigate missing people through physical traces, conflicting testimony, recordings and optional keepsakes. Keep secrets discoverable by players without a fully upgraded Slate.

Maintain forests, snow, desert and island environments, location-specific weather and music. The current seed selects a small watch area with a chosen landscape. The larger explorable world, encounter ecology and long-term quest structure remain goals. Early gear and homes should look repaired from salvaged materials. Reserve pristine firearms and signature heirlooms for exceptional discoveries.

Tom's latest magic request includes **fire, ice, lightning and blood**. Read "lighting" as lightning given the existing thunder ammunition. Keep a separate, protective school for village defense. Give each school its own cost, visible effect, sound, timing and tactical use. Encourage combos with guns and the environment while keeping accurate fire effective. Make the consequences of a spell understandable before the player commits.

The working build includes paired weapons, ranged and melee options, unique damage and reach values, customized fittings, a five-school spellbook, a fox companion, and an upgradeable Field Slate. See the [morning review](MorningProgress.md) for version-specific tests and gaps. The older sections below preserve the history of the concept.

This is a working design reference. **Lastwatch** is a project name. Mira, the beacon, Sunreed, the named enemies and any story pitches are provisional. The first slice tests a small part of the game. Its map, three-night structure, combat values and rewards do not set the scope or balance of the full campaign.

**Release status.** The shared **0.1** playtest is frozen. **0.3** is a private development effort and must stay out of distribution. The plans below describe design goals. They make no claim about which features are complete.

## First playable slice (0.1)

The Unreal Engine 5 prototype has one first-person village defense encounter with three approaches to a shared beacon. The rules support solo play and up to ten cooperative players. Live multiplayer performance still needs playtesting.

- **Day.** Harvest Sunreed for shared timber. Talk to Mira for elemental charges and a clue about the next enemy. Choose where to build, reinforce or repair barricades. Timber can also repair the beacon. A majority vote starts the night.
- **Night.** Aim and fire a rifle, reload and switch between FMJ, fire, frost and thunder. Skeletons have a vulnerable chest knot, the drowned have a shoulder sac and horned wardens have a fragile horn joint. Accurate hits deal extra damage. Fire burns, frost slows and thunder jumps between nearby enemies.
- **Progression.** Kills earn experience. Choose stronger shots or faster reloads. The drowned yield charges and wardens yield timber. Dawn restores the crop and gives the team another chance to prepare. Hold through three nights to win. Losing the beacon ends the defense. Players can vote to restart.

## Survival slice proposed for 0.3

Tom's feedback gives the next playtest a question to answer. Can a few people in a struggling settlement use daylight, sound and fortifications to keep each other alive until sunrise? Keep the test local enough that players can learn the approaches and see how their choices change the night.

- **Survive until dawn.** Make elapsed night time the survival objective. Let the clock keep running through quiet stretches. Fortifying a route, drawing danger away or avoiding a fight can buy time. The wave playtest worked well enough to keep as a separate option with a finite enemy count.
- **Give attackers a reason to arrive.** Test enemies roaming outside the homes, hearing activity and navigating toward the people who made the sound. A gunshot on the road might draw a search away from a house. A barricade should affect how an attacker reaches the people inside. The settlement needs no portal in its centre to explain an attack.
- **Show how people live.** Start with modest, patched dwellings and improvised defenses. A repaired roof, a boarded window or a gate built from salvaged timber should tell the story of a community still struggling to survive.
- **Test three connected relics.** Let players discover that the realms are settling, that magic responds to them and that they can restore balance. Try requiring all three relics to finish a local story. In one [proposal](StoryProposal.md#the-village-well), the watch saves a contaminated well and decides who can draw water. The prototype count, objects and outcomes are provisional.
- **Craft a way to navigate.** The Field Slate is a salvaged, handheld watch. Craft three separate upgrades to log rumors heard in conversation, chart the places the bearer has visited, and sense a nearby relic. Each player's chart starts blank. A friend can tell you about the camp without filling your chart. A faint pulse helps you find a relic without handing you coordinates or an unexplored map.

### Tom's follow-up for discussion

The collision may have broken Earth's continents into inhabited fragments divided by wider stretches of water and desert. Tom suggested a tutorial scanner for nearby magical beings. Clearing hostile activity might let the watch build a device in each region to draw out its ruling creature. A liberated area would keep the magic that sustains life there. The geography, activity meter, regional machines and boss progression remain discussion ideas outside this playtest.

## Controls and combat direction

Default to **Left Shift** to sprint, **Space** to jump and **Left Control** to crouch. Let players rebind controls in **Options**. Sprinting has no time limit. Keep the climb-anything system and energy bar shelved.

Keep enemy-specific weak spots hidden. The current firearm balance awards 1.5× damage to the head or 2× to a species-specific weak spot. The two bonuses never stack. A leg hit cripples movement. Let NPC accounts and the enemy's own anatomy teach these vulnerabilities without floating targets or automatic highlights.

Gun customization should change what players can do and how the weapon feels. A useful test is whether two players can build different versions of the same rifle for different jobs. Give gunfire a sound appropriate to its caliber and distinguish different barrel lengths even across similar calibers. The suggested .308 and 7.62 examples are listening tests. The final weapon list remains open.

## Wider vision

[The Mercy Line](StoryProposal.md) is one possible campaign for review. Its cast and events are separate from the playable test.

**Identity.** A standalone, Stardew-inspired shooter RPG with farming, relationships and more demanding combat. The camera is first-person in a 3D world built in Unreal Engine 5. Aim matters and gunplay should feel excellent. The working art direction is *Painterly Frontier*, cozy in daylight and genuinely frightening after dark. Minecraft modding and Minecraft-like visuals are outside the concept.

**Premise.** A conjunction of spheres brought humanity's Earth into contact with a realm of magic. All enemies originate in that realm, including skeletons, zombies and demons. For roughly twenty years, the two realities have been out of balance. Survivors believe they are witnessing the end of the world. The exact year remains open.

**The player's role.** In Tom's story direction, the universe is beginning to settle into a new balance. It seeks to preserve both humanity and magic. The player is a new conduit through whom the two realms can reach that balance. Players should discover this gradually, starting with small changes they can observe around home. **Humanity must retake Earth while keeping magic alive.** The invading forces, the magical realm and magic itself are distinct. A victory against the invasion can leave room for magic in daily life.

**Moral paths.** Support good, neutral and evil ways of reclaiming Earth. A conduit might share protection with people at personal cost, put the safety of one settlement first, or exploit others' dependence on magic. Let those decisions change who stays, what the village can build and whom the players can rely on later. Restoring balance gives people a future. How they treat each other in that future is up to them.

**Story and discovery.** Build a central narrative with cutscenes and extensive background lore. Village defense, exploration, quests and relationships should gradually reveal the history of the two worlds. Recovering relics is required to complete the story. Each find should help explain what happened, how the conduit works or how humanity can reclaim territory. A villager might recognize a place on an old map, turning a discovery in the wilderness into a rescue or a defense at home. The relic count, the nature of the conduit and the specific plot remain open for review.

**A changing world.** Tom proposed an evolving, partly generated world. Let a world seed shape the starting geography and routes, with room for authored settlements, clues and story locations. Exploration should turn up different discoveries across seeds. Within a shared world, people, events, construction and damage should keep changing familiar places. The compact survival test covers one local defense problem. The larger world needs room for journeys, new settlements and the long effort to retake Earth.

**Danger after dark.** Roaming enemies listen, investigate activity and find routes into towns in search of people. Where survivors gather, what they do and which routes they fortify should influence where danger develops. Give players reasons to listen, stay quiet, reinforce a house or lead a threat away from someone vulnerable. The wider survival loop should work without fixed waves or an enemy portal at the base. Later player-built teleporters serve a separate travel purpose.

**Daily life.** Grow crops, fish, raise animals, forage, craft, trade, build relationships, explore and take quests. Construct buildings, bases and defenses. Protect the village at night. Repair damage, recover and uncover more of the story at dawn.

**Required environments for the wider game.** Include a broad variety of places to explore, including a snowy region, a desert and an island environment. All three are future requirements. The current playtest is limited to a single alpine village and its approach roads.

**Travel and progression.** Leave the main base to explore new, procedurally generated areas. Some places open after specific tasks. Danger rises with distance while exploration stays inviting. Later, players can build teleporters with resources to return to base. No per-use cost has been set. Each activity, including farming and shooting, should have a skill tree. Some advanced skills unlock through practice. Dual wielding was an example of that idea. Exclusivity remains undecided.

**Companions and unique items.** Give companions their own branching skill trees and upgrades that change how they help in quests or village defense. Reserve unique items for a select few NPCs or companions. Each should have a personal history, a memorable way to earn it and a character-specific effect. Most characters have no signature item. Pip can guard the beacon or scout. Mira’s bell and Kit’s brass link are the current special items. These personal rewards serve a different purpose from the relics needed to complete the main story.

**Quests and rewards.** Offer plenty of quests. Animal companions help with some and are required for others. Include meaningful loot, exceptionally rare finds, unexpected discoveries and random Easter eggs. An island relic leading into a wild quest illustrates the intended sense of surprise. Set ambitious, achievable goals and give players a substantial late game. The main story can end while play continues.

**Weapons and magic** should work as a team. Pistols, rifles, shotguns, submachine guns and melee weapons have different movement, reach, handling, damage and sound. Keep two weapons equipped with one active. Show damage and trade-offs at the bench. Support FMJ, fire, frost and thunder rounds. Differentiate ignition, ice fractures, electric arcs and the health risk of blood magic. The relics and well choice influence recovery, power or ward range. Future advanced arts and unique gear can grow from practiced skills and character relationships.

**Enemy knowledge.** Every enemy type, including each boss, needs a distinct weak spot that makes sense in its anatomy or history. Conversations with villagers can provide practical advantages, including useful items, clues about enemy vulnerabilities and hints about what an enemy might drop or what the reward can do.

**Threats.** Progress from skeletons to zombies to demons and harder foes, with mixed groups possible. Difficulty follows the world's day count. Day 10 should be relatively easy and day 300 very difficult, even for a newcomer joining that world. Include random events, surprise bosses and many boss fights with distinctive patterns and animations.

**Villages.** Give each village a distinct theme and buildings shaped by what its survivors can salvage, repair and afford. Even a humble settlement can have a recognizable craft or local tradition. NPCs live through day and night, have varied schedules and random skills, and work inside places suited to their jobs, such as a forge or bank. Give each person fresh daily dialogue, voice lines and an individual, natural-sounding voice. Relationships should matter throughout the game.

## Possibilities and open decisions

- **Ideas for review** include an underwater area, weather, world quests, raids, heists, seasonal threats, festivals for relationships and quests, outpost supply runs and scouting clues about the coming night.
- **Village roles** could depend on relationships. Rescued specialists might farm, fish or mine for the player. Village themes might shape signature defenses, such as stronger traps in a forge village.
- **Still open** are the detailed plot, exact timeline, balance, implementation and multiplayer scaling. The full game should support at least ten players. Tom was mentioned as a possible playtester.
- **Feasibility only.** The discussion of 4K ray tracing on an RTX 5090 left performance targets open. Unreal Engine 5 or Kling were possibilities for cutscenes. Suno was also mentioned as an optional production tool.
- **Set aside.** First-person replaced the earlier top-down idea. Climbing anything, an energy bar and sprint limits are shelved for now.
