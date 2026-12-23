# Genesis • Implementation ledger

15 December 2026 · [Live design](https://docs.google.com/document/d/1cxn73kDT4AY99eUfBJTVo0aCNgqsDLEtkAsd6EKsGtc/edit) · Sections refer to the 699-line project snapshot. The live document's last modification preceded that snapshot. This is the first implementation pass. Every item below remains open for campaign release unless explicitly verified there.

## In-game test record • 15 December 2026

The native panel, affinity switch, animated status indicator, two training targets, original Spirit Edge equipment, blade tint and moving embers ran in Ori. The practice overlay stayed visible through a scene change into Inkwater Marsh. The original, Ember and Radiant modes were selected in live gameplay. A practice hit on target A dealt 10, the ready seal appeared after three seconds, and a second hit read 40. These are simulated targets.

The player's recording at 1.25–2.6 seconds showed multiple orange flashes on and below the player. The stock swing around 45 seconds had a single clear contact. Even the three empty baseline swings reported 135, 107 and 111 collision callbacks. The revised build counts those callbacks for diagnosis only. It attaches soft light to the original blade and limits bursts to accepted damage, ground contact and the training orb. The revised blade was captured in game. Enemy-specific burst placement, environmental props, native blue hit art and damage attribution still need controlled checks.

### Slash and contact review

The 11.10.07 recording shows the red ground burst, a blue-white flash around Radiant at 14.46 s and a blue-white airborne slash beyond Ember's orange blade at 48.16 s. The previous practice log confirmed groups of four and nine suppressed renderers on Ember contacts.

The next practice build reduces Ember's halo and uses 14 sparks instead of 19. Radiant gets a stronger gold blade, eight short rays and a warm corona. All variants now handle spawned ground and hit effects. The sword's SpawnEffects callback also checks for a live trail and shockwave and applies temporary renderer colors. Check for ground/air trail and wave entries in the practice log. A missing entry means the corresponding renderer was not confirmed. Review actual footage for residual blue effects. F1 clears variant bursts. Capture the first Ember and Radiant impacts automatically, or use F3 for a manual swing capture.

### Enemy feedback and slash trails

The 11.19.23 video shows a gold blade followed by a blue cloud around 53.63–53.90 seconds. The session recorded three or four wave renderers per swing. Combat samples include real enemy hits of 4 then 3 with Umbral and 5 with Ember. These observations are consistent with the damage rules. Target identity is absent from the sample so a controlled same-enemy comparison remains useful.

The next build adds a 115 ms blade trail, a wider Radiant glow and screen-space particles anchored to each affected enemy. Ember sparks rise, Umbral motes orbit and Radiant fills a ring over three seconds. A ready star remains until consumption. Watch for alignment on large enemies, residual blue light and abrupt trails on fast reversals. The practice folder saves the first visible mark per affinity and the ready seal as Mark-*.png. Native tests cover refresh, expiry, pause and consumption. Visual acceptance requires new gameplay footage.

### Elemental Regeneration • practice controls

The practice loadout now uses Regeneration in the utility slot. G cycles Fire, Radiant, Frost, Lightning, Wind and Base while ready. H casts independently of sword affinity, including when F6 hides the panel. This is a keyboard prototype. Gamepad bindings, equipment menus and final tuning remain open.

| Mode | Practice behavior |
| --- | --- |
| Base | One second to cast, then one energy unit over five seconds. |
| Wind | Cast in 0.7 seconds. |
| Fire | Also restore 8% of maximum health per second for five seconds. |
| Frost | Absorb up to 10% of maximum health during the aura. Verify against invulnerability frames. |
| Lightning | Direct sword, bow or hammer hits grant 0.2 energy with a 120 ms minimum interval. Overcharge ends after a 1.5 second gap or five seconds total. No passive gain. |
| Radiant | Hold for one second, then release for 10% health, scaling to 25% over three more seconds. Full charge releases automatically. Taking health damage interrupts casting. No passive gain. |

The base timing, energy rates, Lightning windows and automatic release are prototype choices. Test with missing health or energy. Auras are projected at Ori's position. Look for Regen-*.png screenshots in the practice folder. Native timing tests passed. Verify resource changes and visuals against gameplay before accepting.

### Reading Spirit-Edge.csv

The first three rows are isolated original attacks, grounded in Inkwater Marsh. Mean move duration was 474.8 ms, with a range of 473.0–477.5 ms. The reported effective damage was 4, collision radius was 1.5 world units and the largest sampled base-to-tip distance per swing was 2.829–2.842 units. That distance measures the projected-plane length of the collider segment in world coordinates. It does not measure total attack reach. Subsequent rows include player-controlled swings and chained attacks. Do not mix those durations with isolated attacks. No enemy was hit in this sample. A startup value of −1 means the start callback was not observed. The segment end sometimes coincides with move exit, so these numbers cannot establish the active damage window.

Automated reviews and manually armed swing captures append data to runtime/Practice/SwingSamples.csv. For future balance comparisons use the same upgrade, shards, enemy and distance. Separate grounded first attacks, combo stages and aerial moves. Log accepted enemy damage, expiration and incoming hits before drawing conclusions about Frenzy or Veil.

### Save protection

An early staged campaign overwrote the local automatic backup saveFile1_bkup0.uberstate. The main campaign save was unchanged. The affected file was restored from build/pre-campaign-backup after checking both file hashes, and the test copy was retained under Practice/SandboxSaves. All 144 original .uberstate and .bindata files then matched the pre-test SHA-256 list. The development builds now suppress automatic backup creation, rotation and deletion. Rechecks after loading and swinging matched the same list. This does not establish safety for cloud profiles, manual backup management, settings or other game versions. Do not use production saves.

## What runs now

| Area | Evidence and limits |
|---|---|
| Steam build 5845748 | Earlier game session displayed the Genesis title label, entered an isolated local save and detached. The original Steam launch lacked the label. Both sessions hit Windows heap error 0xC0000374. See Compatibility.md. |
| Practice UI | Open Genesis.html in a desktop browser. Cycle a slot by selecting it again. Apply a valid draft, then open Practice. Choose A or B, strike, wait, pause or take a hit. Return to the well to edit. Practice is local and single-player. |
| Loadout | Four typed slots, weapon or utility wildcard, duplicate rejection and separate affinity. Native tests exercise invalid locations, late combat and unlock changes. The test profile assumes a well and supplies a small unlock set. F4 explicitly grants the practice sword. |
| Combat | A successful Edge strike applies a mark. Early hits restart Radiant. At three seconds the next eligible hit consumes it once for 4× base damage, interpreting 300% as additional damage. Native tests cover independent targets, paused time, unequip, expiry, reset and exact boundaries. Practice shows the charge, diamond, ready sound and burst. |
| Practice progression | One refundable Quick Recovery point, a hidden spark above the blade on Seeker, and Traveler’s Bargain. Apply to remember the discovery and purchase in browser storage. The price is an example. The local profile keeps a previous copy and refuses to overwrite an incompatible save. |
| Art | The offline practice blade is original placeholder artwork. Fire wisps, sparks, trail, gold countdown and purple veil are drawn on a browser canvas. The experimental game build instead targets the existing SwordRenderer on show, restores tint on hide or disable and draws animated soft particles from the blade transforms. No game assets exported. |
| Experimental DLL | Opt-in only. Reads the applied build, checks data, and uses the Edge affinity when the sword is slotted. Direct Sword, Bow and Hammer hits are candidates for target modifiers. Enemy damage attribution depends on the owner reference. Confirm both paths on the Steam build. The live panel includes target tests and one sword binding. Talent trees, shield, the complete hotbar editor and Seeker remain outside live gameplay. |

### How to reproduce

From the checkout root, build with `Expansion\build.cmd`. Run `GenesisTests.exe` from `Expansion\build\phase1\runtime`. Use **Export applied** in the HTML menu to save Genesis.json. In PowerShell, `.\Expansion\Play.ps1 -PrepareOnly -PracticeBuild "$HOME\Downloads\Genesis.json"` stages the experimental build without launching it. Adjust the export path if needed. Omit -PrepareOnly only to test in the staged game with a disposable local profile. Ordinary Play.ps1 retains its separate DLL. The practice build uses runtime\Practice\SandboxSaves. Do not sign into cloud profiles or use production saves. Leave the game's Steam launch options alone.

### Provisional values

The practice encounter starts with 100 health, two 200 HP targets, 10 outgoing and 12 incoming base damage. Ember and Umbral change both directions by +25% and −25% respectively for four seconds. The shield absorbs 20 for up to six seconds. Recovery changes from 500 to 450 ms. The shop preview discounts 100 to 90. These values support comparison and need tuning. Sentry and periodic hits are excluded until their seal rules are decided.

## Next gates • §§8, 11

- [ ] Resolve the shared shutdown defect. Recheck a normal exit, original Steam menus and progression, unmodified game fingerprints and save hashes. Verify the developer profile after failure, restart and removal.
- [ ] Confirm sword shader properties, restore on combo interruption, death, unload, pooling, weapon swaps and cutscenes. Verify the damage resolver runs once per accepted hit, respects enemy identity, immunity, multi-hit attacks, menu pause, scene changes and owner attribution. Capture comparison frames on the same attack with and without affinity.
- [ ] Move the menu into the game's Spirit Well and Glades flow. Query real location, unlocks and combat again at Apply. Implement atomic game bindings and recovery if a binding fails. Test remappable fourth action, keyboard, controller, focus, cancellation, aspect ratios, scaling and accessibility. Replace placeholder art with live previews of the original equipped models.
- [ ] Finish launcher detection, folder picker, build and mod conflict checks, original/expansion choice, session handshake, stale launch recovery, diagnostics, package ownership, uninstall and offline testing. Add safe mode, per-system switches, structured logging, debug unlocks, encounter setups and status/resource visualization. Verify toolkit and dependency versions on updates.
- [ ] Establish Steam user plus immutable campaign identity before game persistence. Handle empty slot reuse, copies, restores, corrupt files, rollback, migration, backup recovery and newer schemas. Store inventory, unlocks, loadouts, affinities, talent trees, Seeker, discoveries, quests, challenge tiers, clears, skull sets, claimed rewards and optional arena records. Validate temporary writes and replace atomically. Exclude active timers. Keep telemetry optional.
- [ ] Unify browser and native catalogs and rules behind generated data or a shared implementation. The HTML embeds an initial catalog. Changes in skills.json currently affect native validation only. Add parity tests, durable IDs and end-to-end migration fixtures.

## Build systems • §§1–4

- [ ] Implement movement and energy consumption for Launch and momentum-preserving Blink. Cover all six affinities on each, including origin vs destination, delayed pulses, gusts, crystals, tempo extension, seals and Veil.
- [ ] Implement six-second or capacity-limited Shield in game. Add Wind knockback, Fire ring, Frost crystals at two seconds and 35% slow, Lightning charge and decay, Radiant burst scaling 50–200%, Umbral retaliation. Verify the practice Regeneration variants from §4.1.4 and integrate them with the full loadout UI.
- [ ] Complete the following matrix. Only Ember, Radiant and Umbral Edge currently have experimental rules. All entries need final art, audio, live integration, acquisition, shared upgrades, interaction tests and balance.

| Skill | Variants in §4.2.3 |
|---|---|
| Spirit Blade / Spirit Edge | Tempest Fang, Ember Edge, Umbral Edge, Radiant Edge |
| Spirit Hammer / Spirit Smash | Ember Maul, Frost Hammer, Thunder Hammer, Radiant Hammer |
| Spirit Arc | Volt Arc, Ember Arc, Frost Arc, Radiant Arc |
| Spike | Inferno Spike, Glacier Spike, Storm Spike, Umbral Spike |
| Spirit Star | Tempest Star, Frost Star, Storm Star, Radiant Star |
| Blaze | Wildfire Blaze, Frostburst Blaze, Stormburst Blaze, Umbral Blaze |
| Sentry | Dusk Sentry, Ember Sentry, Frost Sentry, Storm Sentry |
| Spirit Spear | Inferno Pike, Tempest Pike, Storm Pike, Radiant Pike |
| Spirit Glaive | Frost Glaive, Blaze Glaive, Storm Glaive, Umbral Glaive |
| Spirit Whip | Tempest Lash, Ember Lash, Frost Lash, Umbral Lash |

- [ ] Implement per-skill trees for all weapons, utilities and movement. Add reliability, identity, affinity interactions and alternate capstones from §4.3. Test passive removal, both wildcard types, synergy windows, easier vs mastery patterns, shared vs per-skill points, progression sources and respec at the Talent Mirror.
- [ ] Wire hidden rooms, lore, treasure, puzzles and discoveries to a distinct Seeker economy. Complete Echo Sense, Old Paths, Wisp Memory, Treasure Chain, Cartographer’s Patience, Map Sense, Treasure Instinct, Keystone Fortune, Traveler’s Bargain, Magnet, Ancient Echoes. Validate discovery deduplication and lasting benefits across build swaps, death and reload.
- [ ] Resolve §2’s ≤20% gain per patch against §4.4’s possible ~200% initial baseline. Measure clear times, incoming damage, energy, survival and resource use across builds before choosing targets.

## World, encounters and delivery • §§5–7, 11.5

- [ ] Genesis. Complete ten Glades side quests and NPC arcs. Implement Variant Forge recipes, costs and upgrades, Talent Mirror and rotating daily/weekly Quest Board. Prove one quest through forge unlock, guardian, first-clear reward, replay gate, clean retry and no duplicate reward. Build three guardians, two returning encounters, Remnant variants with new patterns and loot, and the first boss rush. Reconcile boss counts and patch placement with §§5–7.
- [ ] Expand Luma Pools for Vorluk and water dash streams, Mouldwood for Silka and lantern arenas, and Windswept Wastes for Khati and the caravan escort. Give each a quest chain and readable phases.
- [ ] Prove one original room with collision, camera, parallax, lighting, streaming, checkpoint restore, map, save and safe return before larger zones. Plan the environment authoring pipeline.
- [ ] Echoes of Nibel. Return quest, Black Root Burrows puzzles and Gloom-Touched Spirit, Thornfelt gas and Great Hornback Beetle, cooled Mount Horu and Blazing Wolf. Add NPCs, lore routes, discoveries, variant wave 1 and boss remixes.
- [ ] Crystalline Dawn. Crystal Caverns vertical traversal, prism puzzles, Shard-Titan Skora, talent extensions, variant wave 2, additional gauntlets, Skulls, remixes and crafting sinks.
- [ ] Skybound. Skyreach Canopy traversal, aerial combat, Zephyrion the Stormroot, mobility trials, remixes, mastery records, leaderboard and final variants. Plan optional minor updates, cosmetics, quality-of-life changes and regression checks for older builds and rewards.
- [ ] Design distinct Blazing Wolf, Frost Beetle, Storm Mora, Radiant Shriek Echo and Umbral Spider mastery fights. Add structured waves, pressure survival, boss interruptions and mobility trials. Tune Standard, Very Hard and optional Extreme runs without requiring a single build.
- [ ] Hard Skulls include No Healing, Fragile Vessel, Withered Strikes, Swift Hunt, Relentless Tide, Glass Spirit, Shattered Focus, Forced Technique. Assist choices include Mending Light, Steady Pulse, Soften the Blow, Clear Mind, Mercy Window, Lighter Tide. Test combinations, separate assist and prestige records, scoring, tiered rewards, materials, cosmetics, badges, Seeker rewards and one-time claims.
- [ ] Optional PvP requires a solo-scope decision. Prove movement sync, hit authority and disconnect recovery before 1v1, 3v3 and 6v6 capture the flag. Cover five-minute rounds, loadout lock, curated arenas, separate tuning, limited energy and healing, contested channelled pickups, guardians, persistent momentum, anti-stall rules, comeback routes, scoring, cosmetics and no PvE dependency.

## Presentation and review • §§9–10

- [ ] Keep original in-game weapon shapes, joints and timing. Attach trails, embers, impact bursts and readable target states. Cover Wind, Fire, Frost, Lightning, Radiant and Umbral across attacks, skills, hazards and encounters. Check foreground clarity, reduced motion and color-independent tells. Capture menus, equipment, impacts, states and motion for every visual review.
- [ ] Build original encounter art, guardian and returning boss animations, arena kits and readable hazard telegraphs. Add icons, descriptions, respec confirmation, charge, tempo, seal and veil feedback, challenge and arena HUDs, wave pressure, modifiers, mastery and reward screens.
- [ ] Produce elemental and combat sounds, boss themes, remix layers, gauntlet intensity and Skull cues. Finalize movesets, teach new combinations, playtest difficulty and synergy dominance, then organize closed alpha feedback and signup.

## Verification record

Native release build and GenesisTests passed. Browser checks exercised the 10 → 40 sequence, pause, profile reload, wildcard rejection, alternate utility, talent, Seeker claim and JSON export. The staged Umbral export passed native validation. DLL hashes and save paths differed across launch profiles. These checks do not prove live combat, controller behavior or a clean shutdown.
