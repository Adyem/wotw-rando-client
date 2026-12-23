# Genesis · Ori and the Will of the Wisps

Genesis is a fan-made gameplay expansion for the Windows Steam edition of *Ori and the Will of the Wisps*. This fork builds on the Ori Randomizer client and modloader. Start a standard adventure or generate a randomized world, then choose which expansion systems to enable for that save.

**Genesis 0.1.9** · [Roadmap](ROADMAP.md) · [Patch notes](#patch-notes) · [Build and testing guide](Expansion/README.md) · [Compatibility notes](Expansion/docs/Compatibility.md) · [Expansion source](Expansion/src)

> **Development build.** You need your own Steam installation of Ori. Keep backups of your saves. Use the local build and launch scripts below.

## Gameplay overview

| System | How it plays |
| --- | --- |
| New Game | An empty slot opens one setup screen for difficulty, randomization, talents, elemental weapons and skulls. |
| Existing worlds | The save card shows Vanilla or Randomized. Select it to go directly to Continue, Quick Access and Backup Saves. A read-only panel shows the world's settings. |
| Talents | Spend 27 shared points across Offense, Utility and Movement. Earn separate exploration points for Seeker. |
| Ability Wheel | Arrange 12 slots per save and preview an ability’s elemental variants before equipping it. |
| Affinities | Change how attacks behave, from timing a Light seal to planting delayed ice crystals. |
| Skulls | Combine up to twelve optional difficulty modifiers when creating a world. |
| Practice | Use the in-game debugger, a stationary enemy copy and recorded combat comparisons to try builds. |

## Build and launch

The scripts target **Windows x64**, Visual Studio 2022 Community with Desktop development with C++, ATL, LLVM/clang-cl, CMake and Ninja. Enable Git long paths before cloning. The first dependency install needs network access.

```powershell
git config --global core.longpaths true
git clone --recurse-submodules https://github.com/Adyem/wotw-rando-client.git
cd wotw-rando-client
```

For the combined client, place a bootstrapped vcpkg checkout at `.tools\vcpkg2`. Install the [Ori Randomizer](https://wotw.orirando.com/) with its seed generator and have Python 3 available. The tested randomizer client is `39be8fac` with seedgen `d94ecfc9`. Run these commands from the repository root, checking each build succeeds before continuing.

```powershell
.\Expansion\build.cmd
python -m pip install --only-binary=:all: --target .\Expansion\build\ipc-tools pyzmq==27.1.0
.\Expansion\build-world.cmd
```

Start Steam, close any running copy of Ori, then choose a launcher.

| Launcher | Purpose |
| --- | --- |
| [Launch.cmd](Launch.cmd) | Start Genesis through Ori’s Steam entry after [one-time setup](Expansion/README.md#steam-launch-options). Play in Steam still opens the original game. |
| [Standard.cmd](Expansion/Standard.cmd) | Play standard campaigns with the expansion. Only the first build command is needed. |
| [Practice.cmd](Expansion/Practice.cmd) | Start practice using the same persistent save folders as Launch. |
| [WorldPreview.cmd](Expansion/WorldPreview.cmd) | Try the combined client using a fresh copy of the practice saves. |

If Steam uses another library, point the launcher at the folder containing `oriwotw.exe`.

```powershell
.\Expansion\Play.ps1 -Game 'D:\SteamLibrary\steamapps\common\Ori and the Will of the Wisps'
```

The [launcher](Expansion/Play.ps1) checks the executable, Unity libraries and metadata against the supported build. It copies the executable and libraries into `Expansion\play`, links the installed data folder and loads the mod at runtime. It leaves the original Steam binaries in place. If a version check fails, check the selected folder and game version before continuing.

**Save location.** Back up `Expansion\build\phase1\runtime\Practice` before cleaning build output. It includes standard saves under `SandboxSaves` and randomized campaigns under `Worlds`. Keep the expansion progress files with their native saves. A slot occupied in both locations is blocked until the conflict is resolved.

## Create a world

1. Select an empty slot and choose the game difficulty. Enable talents and elemental weapons independently.
2. Leave randomization off for standard item locations, or enable it and roll a seed or enter a fixed one. Configure the starting location, logic difficulty, tricks, doors, goals, presets and header options in game.
3. Choose any combination of skulls. Review the damage preview, then start the game.

The combined client can switch between standard and randomized saves through the title screen without restarting Ori. Each randomized slot keeps its seed, reward placements and settings.

On **New World**, highlight a setting for help. On **Seed**, use LB or Q to roll a new seed, RB or E to enter text, or A to edit the current seed.

Open **Randomizer settings** for **Start and logic**, **Goals**, **Launch Fragments**, **Items and upgrades** and **Travel and shortcuts**. Use LB and RB to reach **Map**, **Controls** and **Presets**. Changes take effect immediately. B returns to the list and keeps your changes.

New randomized worlds and the four built-in templates start on **In Logic**, show Spirit Wells there and skip the separate **Warps** filter. A start at a Spirit Well grants that destination. Other teleporter pickups remain shuffled when enabled. Personal templates keep their saved map choices.

Open **Templates** from New World. Use Right to preview, A to load and **Undo last template** to restore your previous settings. Templates leave the seed and progress alone.

### Talents and progression

With talents enabled, the Talents page replaces the Shards screen. Each of the 22 map shard pickups and five combat shrines gives one combat point. Randomized worlds shuffle all 27 points. Twillen’s lessons improve individual talents. Older saves keep the active allocation and receive one point per recorded shrine reward. Inactive builds are discarded on save.

| Tree | Branches |
| --- | --- |
| Offense | General, Spirit Edge, Spirit Arc, Spirit Smash, Spike, Sentry, Spirit Star, Blaze |
| Utility | General, Regenerate |
| Movement | General, Double Jump, Dash, Bash, Grapple, Launch |
| Seeker | Secret, Magnet, Prospector, Treasure Chain, Archivist, Keen Eye, Merchant’s Memory, Echoes |

The 16 combat branches offer **212 single-rank talents**. Each of the seven weapon branches has 11 choices across three tiers. When loading an older save, Genesis returns points from the four retired starter talents to the shared pool for free. Existing weapon-specific choices stay learned. Offense, Utility and Movement share 27 points. Spend up to five points per branch, including one capstone. Pick at least one talent in each preceding tier. Weapon, Regenerate and Launch bonuses require the corresponding skill on the hotbar. Seeker earns one point per three unique Gorlek Ore finds, up to four. Combat points cannot be spent on Seeker.

**Refunding one talent costs 50 Spirit Light**, including Seeker talents. Spending a point is free. Remove dependent talents first.

### Seeker

Choose any four talents from one branch. Both rows are available immediately. Earn points at 3, 6, 9 and 12 distinct Gorlek Ore finds. On the map, press the left stick or F7 to cycle through learned reports and close them.

| Talent | Effect |
| --- | --- |
| Secret | Reveals hidden passages using the original Secret shard effect. Replaces Map Sense in older saves. In talent worlds this controls secret visibility. |
| Magnet | Doubles pickup attraction distance outside combat. |
| Prospector | Highlights nearby ore locations within 12 m outside combat. Twillen’s lesson extends the range to 20 m. In randomized worlds the marker indicates the original ore location, regardless of the shuffled reward. |
| Treasure Chain | Collect another ore within 90 seconds outside combat for 50 Spirit Light. |
| Archivist | Shows remaining field pickups by region, excluding shops and quests. |
| Keen Eye | Highlights breakable walls within 12 m outside combat. |
| Merchant’s Memory | Lists Twillen’s lessons and standard Torch and Shield offers, plus unlearned Opher skills. In randomizer worlds it reads visible, unpurchased offers from Twillen, Opher and Lupo. |
| Echoes | Stand still for a second outside combat to see the direction of the nearest remaining field pickup. The signal points straight toward it, even through terrain. |

### Elemental weapons

In standard worlds, visit **Twillen** to buy variants. Learn the base ability first. You can buy any variant whose requirements you meet. The four offers cost 150, 250, 350 and 450 Spirit Light and require 0, 2, 4 and 6 ore discoveries respectively. Frost Edge costs 550 after eight discoveries. Switching between owned variants is free.

With elemental weapons enabled, new randomized worlds shuffle **41 variants**, the permanent Torch and Shield as separate items. You can find a variant before learning its base ability. In standard worlds, Twillen sells Torch and Shield for 100 Spirit Light each. Losing the opening story Torch does not remove your purchase.

The **Ability Wheel** has 12 slots per save. A grey slot is reserved for Launch. Once unlocked, choose Launch from the list to move it. Other abilities skip its grey slot. Adding Torch to a full wheel replaces another ability, which stays unlocked. **Affinities** shows only equipped, unlocked abilities. Open the picker to preview variants before you swap.

| Weapon | Elemental variants |
| --- | --- |
| Spirit Edge | Ember Edge, Radiant Edge, Umbral Edge, Storm Edge, Frost Edge |
| Spirit Arc | Volt Arc, Ember Arc, Frost Arc, Radiant Arc |
| Spirit Smash | Ember Maul, Frost Hammer, Thunder Hammer, Radiant Hammer |
| Spike | Inferno Spike, Glacier Spike, Storm Spike, Umbral Spike |
| Sentry | Dusk Sentry, Ember Sentry, Frost Sentry, Storm Sentry |
| Light Burst | Ember Burst, Glacier Burst, Dawn Burst, Dusk Burst |
| Spirit Star | Ember Star, Ice Star, Volt Star, Dusk Star |
| Blaze | Wildfire, Ice Bloom, Sunburst, Eclipse |
| Torch | Ember Torch, Frost Torch, Dawn Torch, Dusk Torch |
| Shield | Dawn Shield, Storm Shield, Frost Shield, Dusk Shield |

**Spirit Star** can trigger talents on both the outward and return hits. Orbit adds 20% damage when you hit again within 1.3 seconds. Ember Star applies Frenzy on the outward hit, Ice Star plants crystals, Volt Star builds Storm Tempo and Dusk Star applies Veil.

**Blaze** rewards positioning. Flashpoint adds 20% damage to direct hits within 3 m of Ori. Wildfire applies Frenzy, Ice Bloom plants crystals, Sunburst applies a Light seal and Eclipse applies Veil. The lingering burn cannot retrigger hit talents, reset a seal or break it.

| Element | How it works |
| --- | --- |
| Fire | Frenzy makes enemies deal and take more damage. |
| Umbral | Veil makes enemies deal and take less damage. |
| Wind | A missed swing sends a gust toward a nearby visible enemy during the strike. Wind weapons are available only in the debugger. Wind Regenerate remains available. |

**Shield** costs 2.5 energy crystals and absorbs 10 damage for up to six seconds. All variants cast instantly in midair. On the ground, Dawn Shield charges from 10 to 25 protection over three seconds. Release to cast early. Jumping while charging cancels the cast for free. An active shield stays up through jumps. Storm restores energy on actions and hits. When Frost ends, it leaves crystals that burst after two seconds and slow nearby enemies by 35%. When Dusk ends, nearby enemies deal and take 25% less damage for four seconds. Ember and Gale are available only in the debugger.
| Frost | Crystals form on the ground or in midair, then burst and slow nearby enemies. |
| Lightning | Weapons start at 95% base damage. Sustained attacks build or maintain Storm Tempo. |
| Light | Apply a seal, wait three seconds, then strike to break it. |

**Light rewards timing.** Give a seal three seconds to mature. An early weapon hit restarts the timer. The weapon that breaks the ready seal determines the bonus after native damage adjustments. Spirit Smash deals 2.5× damage and creates a burst. Other weapons deal 4×. You can apply a seal with one weapon and break it with another.

**Regenerate** starts with Base. Buy variants from Twillen in standard worlds or collect them as shuffled rewards in new randomized worlds. Stay grounded until the cast finishes. You can cast at full health. Jumping while charging cancels the cast for free.

Fire heals over time. Radiant charges a stronger heal. Frost heals half as much as Base and reduces incoming damage by 20% for 20 seconds. Lightning restores energy on attacks and hits for 10 seconds. Wind restores 2 energy over 10 seconds and is the only free cast. Other modes cost the same as Base.

### Skulls

New randomized worlds use the skulls chosen at creation for both item placement and the **In Logic** map. Combat checks account for enemy health and the energy needed to clear each wave. Hollow removes Regenerate from the randomized item pool. Changing skulls in the debugger leaves the original seed logic in place.

Combine **Titan**, **Wrath**, **Colossus**, **Fury**, **Famine**, **Hollow**, **Eclipse**, **Resistance**, **Blood Pact**, **Frenzy**, **Volatile** and **Iron**. Iron returns Ori to the last saved Spirit Well after death. Only the debugger can change skulls after world creation. See the [full modifier table](Expansion/README.md#skulls).

**Titan** and **Wrath** adjust regular enemy health and damage. **Colossus** and **Fury** adjust health and damage for bosses and enemies spawned during a detected boss fight. Each enemy uses one pair only. All four default to +50% when enabled. Use A, Enter, Space or a click to toggle a skull. Hold left or right on the D-pad or keyboard, hold an on-screen arrow, or scroll over the active row to adjust the bonus in 10-point steps from +10% to +400%. At +400% the result is five times the base value. Health changes apply to new spawns. Wrath or Fury stacks with Blood Pact, so +50% Wrath and Blood Pact together triple enemy damage.

## Graphics

Use the FPS limit slider in Graphics to choose 30 to 250 FPS in steps of 5. Move past 250 for Unlimited. Hold a direction to move faster or drag the slider with the mouse. The setting applies across worlds. Unlimited removes the game cap, but V-Sync can still limit the frame rate to your display's refresh rate.

Existing Tempest Fang unlocks and equipment selections carry over to Frost Edge in the same slot.

## Controls

| Where | Input | Action |
| --- | --- | --- |
| Pause menu | LB / RB | Cycle both ways through Map, Talents (or Shards), Inventory, Ability Wheel, Affinities when enabled, and Debugger. |
| Ability Wheel | Up / Down, then A, U or Enter | Browse the centre list and choose an ability. |
| Ability Wheel | Left stick, D-pad or arrows | Aim at a slot or step around the wheel. The gold rings show the destination. |
| Ability Wheel | A, U or Enter / B or Esc | Confirm the swap or replacement, or cancel to return to the list. |
| Talents | D-pad Up | Move from the first row to the branch selector. Press Up again to choose a tree. |
| Talents | D-pad Left / Right, then Down or A | Choose a tree or branch and enter it. |
| World map | LS / F7 | Cycle through learned Seeker reports and close them. |
| Talent node | A | Spend a point or pay 50 Spirit Light to refund it. |
| Affinities | D-pad, then A | Select a weapon and equip an unlocked variant. |
| Twillen | LB / RB, Up / Down, A | Change tabs, select an offer, preview its price and confirm with A again. B cancels. |
| Paused | Right stick click / F6 | Open the debugger. |

**Combat lock** defaults to On in New World settings and on older saves. A soft red glow marks combat. You can still browse talents and affinities and bind abilities to X, Y and B on the wheel. Light grey variants are yours, dark grey variants still need unlocking. Changes to the wheel layout, variants, Regenerate modes and talent choices resume after five seconds of gameplay clear of damage, nearby aggressive enemies, combat shrines and bosses. Choose Off at world creation to skip the lock and glow.

The debugger can grant abilities or Spirit Light, change health and energy limits, prepare a low-health test with full energy, select affinities, change skulls and place a stationary practice target. Use a disposable save for experiments. Some actions persist.

The debugger also offers [15 experimental weapon variants](Expansion/README.md#in-game-practice) marked **Debug only**. They let you try all six elements on the eight weapons other than the Torch. These temporary selections stay out of shops, randomizer rewards, the regular Affinities screen and saved loadouts. Custom menus use the game's own navigation and equipment sounds.

## Testing and development

Run these from the repository root after building. The offline suites check gameplay rules, menu data, seed generation, reward reachability, world isolation, campaign routing, seed refresh and combat report calculations.

```powershell
.\Expansion\Headless.cmd
.\Expansion\WatchTests.cmd
```

The second command watches for edits and repeats the checks. Stop it with Ctrl+C. For in-game verification, [Review.cmd](Expansion/Review.cmd) launches a disposable practice session, drives game inputs and records through NVIDIA ShadowPlay. It needs the game in the foreground. See the [recording guide](Expansion/README.md#shadowplay-move-review) for prerequisites, test batches and output files.

## Remaining gameplay checks

- [ ] Verify health and damage on a boss, an enemy spawned during the fight and a regular enemy already present when the fight begins.
- [ ] Create a standard world and two randomized worlds with different seeds. Save, reload and switch between them without restarting. Verify each world's items, settings, bindings and wheel layout remain separate.
- [ ] Check the [shutdown fault](Expansion/docs/Compatibility.md) in both vanilla Ori and Genesis. Confirm normal exit after saving, then relaunch and verify the save loads intact.

**Also pending**

- [ ] Reopen the wheel repeatedly with Torch and Shield equipped. Check that both icons remain visible, change color with their elements and return to their base colors.

## Patch notes

[Latest patch · 0.1.9](patch-notes/0.1.9.md) · [All patch notes](PATCH_NOTES.md)

## Upstream project

Genesis uses the [Ori Randomizer client and modloader](https://wotw.orirando.com/). The root CMake project builds the upstream client. The Genesis build scripts live in [Expansion](Expansion/). The [original client development guide](https://github.com/Adyem/wotw-rando-client/blob/5e8dffc1e30351b4d3c74c68461516a2fbab9491/README.md#development) covers CLion, VS Code, Visual Studio and debugging.

[Ori Speedrunning Discord](https://orirando.com/discord) · [Randomizer Development Discord](https://discord.gg/tpn9WydSQz)
