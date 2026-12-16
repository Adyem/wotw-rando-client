# Genesis expansion

The Git checkout at the parent directory is the project root. Open **Design Document.url** there for the [live design](https://docs.google.com/document/d/1cxn73kDT4AY99eUfBJTVo0aCNgqsDLEtkAsd6EKsGtc/edit). The text in design is a snapshot from 15 December 2026.

[Implementation plan](IMPLEMENTATION_PLAN.md) | [Local compatibility audit](docs/Compatibility.md)

Run `Expansion\build.cmd` from the repository root on this PC. It uses Visual Studio 2022 Community, clang-cl and vcpkg. Install the Visual Studio C++ desktop tools with ATL, CMake and Ninja. Use a bootstrapped vcpkg Git checkout under .tools/vcpkg2 or set VCPKG_ROOT before building. Expansion/vcpkg.json pins the three loader dependencies to the tested registry baseline. The first setup needs network access. Output goes to Expansion/build/phase1/runtime. The root CMake project is the full upstream randomizer. Use the expansion build for Genesis.

## Running the local development build

### Single-process world preview

Run **WorldPreview.cmd** with Ori closed to try the combined client. Each launch makes a fresh copy of the practice saves in a new review folder. Progress stays in that copy. The preview does not take control of the game or start recording. **Launch.cmd** and **Practice.cmd** still use the previous client while the combined client awaits in-game verification.

The highlighted slot shows Standard, Randomizer or New game. A conflict means that both save folders hold a world at that index. Selection is blocked in this case. A standard game uses native save data and disables the randomizer gameplay rules. Randomized games use their own seed metadata, reward version and client settings. Empty slots still use the combined setup screen.

Build the preview with **build-world.cmd** after the normal expansion build. Use **build-world.cmd compile** for an offline rebuild with installed dependencies. The root manifest no longer requires MIDI. Generated gameplay sources live under build/unified/world-client. Run **WorldPreview.cmd -PrepareOnly** to check copies and runtime DLLs without opening Ori. The two recorded start checks are **Review.cmd -Unified -StandardCheck** and **Review.cmd -Unified -LiveCheck**. Each runs in a separate disposable directory. Also check loading both save types in sequence and returning to the title in the same process.

### Existing launcher

With Steam running and Ori closed, double-click **Launch.cmd** here or run `.\Expansion\Play.ps1` from the checkout root. Select an empty local slot to open **Begin a new journey**. Difficulty, Randomizer, Talent trees and Elemental weapons share this screen. Back returns to the slot list without creating a save. For this build the default Steam path is on C:. The script checks the game files, copies the required executable files into Expansion/play and points oriwotw_Data at the installed game data with a directory junction. Do not edit files through that junction. Use Steam normally for the original game.

**Launch.cmd** and **Practice.cmd** preload the randomizer with an empty seed source. Selecting an empty slot opens the options menu. Starting a new randomized world sends the generated seed to the running client. An occupied randomized slot uses the existing seed and settings. The launcher falls back to standard mode when the client or local event receiver dependency is missing.

Use **Standard.cmd** for a standard campaign without a restart. Switching modes while Ori is running requires a restart because the installed randomizer changes save metadata and reward behavior for the entire process. For a new standard game the launcher restores the difficulty and mod choices, then highlights Start. An existing standard slot stays highlighted until you select it.

The title should show Genesis 0.1.0 and Dev build. Use only a local profile. Local campaign files go to Expansion/build/phase1/runtime/Practice/SandboxSaves. Practice.cmd uses the same saves. The diagnostic switch `-LoaderOnly` runs the older loader without the campaign screen and retains its separate runtime/SandboxSaves folder. Account services and settings can still be shared. The build remains experimental. Windows recorded a shutdown fault on both the staged game and the original Steam launch. See docs/Compatibility.md for the observations.

## In-game practice

With Steam running and Ori closed, double-click **Practice.cmd** in Expansion after building. This starts the staged game with its own local practice slot directory. Stay signed out of Microsoft cloud services. Use only a disposable campaign. The current local test is slot 2 in Inkwater Marsh.

The debugger is a full-page overlay in the paused Map, Shards and Inventory menu. Use the next page from Inventory or click the right stick on any of those pages. F6 is the keyboard shortcut while in the menu. The former side panel and its function-key actions have been removed.

| Control | Action |
|---|---|
| Up / down | Select a row |
| Left / right | Adjust a value, cycle an affinity or switch targets |
| A / Enter | Activate a row or increase its value |
| B / Esc | Return to the game menu |
| Regenerate binding / H in play | Cast the selected elemental regeneration. Hold for Radiant and release after 1–4 seconds. |

### Recovery testing

Select Regeneration test to cancel recovery and set 25% health and full energy. Adjust current HP in steps of five with a minimum of one. Energy steps are half a unit. Maximum health changes by ten and maximum energy by one. The practice limits are 200 and 20. Refill both restores full resources. Changes affect the disposable save. Set the sword and regeneration variants separately. Cast on resume queues a cast after the main menu closes. Queued Radiant automatically charges fully. The right stick only opens the debugger from the big menu.

Select Add Spirit Light below Refill both. Left and right cycle through +1K, +10K, +100K and Custom. Press A to grant a preset or edit Custom. In Custom, left and right select a digit, up and down change it, A adds 1 to 999,999 Spirit Light to the current balance and B cancels. Grants affect the local save immediately.

Grant all skills queues the grant until player control returns. The two Ancestral Light upgrades affect damage. Retain a pre-grant save for baseline measurements. Original sword mode resets only the affinity and its effects. In practice, assigning Regenerate on the ability wheel routes its button to the selected elemental cast. The debugger shows the assigned slot and last cast. The elemental prototype does not charge the original healing cost. All six modes may be cast at full health. Only Fire and Radiant restore health. Regeneration uses the native charge and release states, with a temporary tint on live effects. Base leaves the original colors intact. Fire uses a soft amber-red tint. NativeRegen captures the first charge for each element. The Radiant sword seal has a hollow amber glow and one short pulse when it becomes ready after three seconds. Lower Current energy separately to measure energy gain.

The debugger includes two simulated targets, a timer toggle, the training orb, a next-swing capture and screenshots. Training time can advance independently while gameplay is paused. The first debugger view is captured automatically. Screenshots, SwingSamples.csv and SandboxSaves are under Expansion/build/phase1/runtime/Practice. The debugger's 10 damage test value is independent of Spirit Edge's measured base damage. The four equipment names are a profile readout. The full loadout editor is still a browser prototype. Seeker and combat allocation are available in the in-game talent screen.

## Browser practice build

Open [Genesis.html](Genesis.html) locally to try loadouts, attacks, talent allocation and a hidden discovery. See [the implementation ledger](docs/Progress.md) for verified scope, experimental launch instructions, open risks and remaining design work. The native practice DLL is separate from the default build.

## ShadowPlay move review

Close Ori and stop any manual recording first. Leave Steam and the NVIDIA overlay running. Double-click `Expansion\Review.cmd`. The launcher checks the configured Alt+F9 shortcut and uses the existing capture and audio settings. It needs ffprobe on PATH. Leave the game in front and avoid controller input. Escape stops the test. Allow the console to finish writing the report before closing it.

Each run copies practice slot 2 into its own slot 1 and checks the source hash after recording. Use `Review.cmd -Slot 0` for practice slot 1. The original ShadowPlay file stays in Videos. Open `build\phase1\runtime\review-...\review.html` beside its MP4. Select a row to loop the take with the original on the right. Adjust the time offset if the clock differs from the video. The report uses one-based take numbers. Raw timeline events are zero-based.

Any successful weapon hit before Luminous Seal is ready restarts its timer, including hits from a different element. The seal retains its original source and duration. Fire and Umbral modifiers can coexist with the seal and multiply its payoff. A damaging gust or crystal burst counts as a hit. Applying a debuff without damage does not. Swapping affinity preserves marks on living enemies.

Storm Edge keeps the original tempo damage bonus. Tempest Fang occupies a fifth sword slot and releases a gust each swing. In standard play it requires Spirit Edge, eight ore discoveries and 550 Spirit Light. Existing randomized worlds retain their original placements. Generate a new world with elemental weapons enabled to include Fang.

Frost Hammer, Glacier Spike, Frost Arc and Frost Sentry plant ice at the impact point. The crystal grows, brightens before detonation and breaks into fragments. Enemies can leave the area before the burst. The movement penalty reduces short movement steps by 35% for two seconds. Large jumps in position are skipped to avoid pulling an enemy back after a teleport.

Use `Review.cmd -ArsenalCheck` for 26 ground comparisons on an open ledge. Each group starts with the original move and then cycles through four affinities. Tempest Fang is an additional sword take after the sentries. Hammer and Spike area effects, Frost Arc and the Tempest Fang gust require a separate gameplay event. The tester aims bow and spear along the ledge. It logs the native visual layers it sees in `timeline.csv`. Review the video for color and timing, especially for the brief flight between release and impact.

Use `Review.cmd -SentryCheck` to look for nearby enemies and record all five sentries firing. This test restores player health and caps direct sentry damage in the disposable session. It retries at another site if a new turret fails to fire or deal damage. Frost also requires a crystal. Check `slow-applied` and `frost-slow` in the timeline separately to distinguish a crystal burst from a successful slow. The in-game camera and target movement can still put a shot out of frame.

The 35 takes cover single, three and five sword inputs on the ground and in the air for Original, Ember, Radiant and Umbral, then original Regenerate and six practice modes, then four live enemy trials. Five airborne inputs use a double jump. The tester records actual ground and air swing counts and requires a heal completion event. It caps direct sword hits at one damage during enemy trials so a target can survive the seal delay. Enemy availability and camera framing depend on the copied checkpoint. A missing mark, missed hit or missing Radiant ready pulse needs another take. Use `Review.cmd -Retry` to replay the four long aerial takes, heals and enemy checks. Observed events still need visual review.

## Talent and weapon practice

Use Practice.cmd and open the debugger from the big menu. Grant all skills, choose an affinity for each weapon and enable Talent mode. Open Shards to view talents. LB and RB change game screens. Press Up from the first talent row to choose a branch. Press Up again to choose Offense, Utility, Movement or Seeker. Left and Right move within the focused row. Down or A enters the selection. Each tree remembers its last branch. A allocates or refunds a point. Gold choices are owned, cyan choices are available and dim choices are locked. The footer explains the current restriction or cost. B closes the menu.

Run `Review.cmd -TalentCheck` to record two consecutive Fire Regeneration casts, spend a shared point, check that a required talent cannot be refunded, refund the new choice, switch weapon branches and visit all four tabs. The test uses simulated button presses and a disposable save. Before opening the copy, the tester selects an empty slot, captures NewGame.png and backs out without creating a save. It captures the branch and tree selectors alongside the recording.

Offense lists General, Spirit Edge, Spirit Arc, Spirit Smash, Spike and Sentry. Utility lists General and Regenerate. Movement lists General, Double Jump, Dash, Bash, Grapple and Launch. Each has 15 single-rank choices and a five-point limit. One choice in every previous tier is required. Only one capstone can be active per branch. Weapon, Regenerate and Launch bonuses follow the hotbar. General bonuses apply across skills. Resilience in General Utility reduces incoming damage by 15%. Old weapon allocations in the same position now give Firm Grip. Double Jump, Bash, Dash and Grapple use the latest talented move's first-hit window. Grapple triggers on a fling. Active choices and six saved builds retain their old indices when loading earlier saves. Seeker spends its own points, one per three distinct ore finds for the first four points. Its current rewards are Map Sense, Magnet, Prospector and Treasure Chain. Magnet doubles the native pickup attraction distance. Saves with Hazard Sense selected receive Magnet in the same slot.

The 22 shared points cover 22 of 210 choices (10.5%) per build. Offense and Movement each have six branches with 90 choices. Utility has two branches with 30 choices. Each branch allows five of 15 choices (33%), including at most one capstone. A spread of 10 Offense, 4 Utility and 8 Movement spends all 22. Seeker’s four separate choices do not use this budget. The upstream [location list](https://github.com/ori-community/wotw-seedgen/blob/d94ecfc999eb0e16ffcbafac071ca13f6f0ee6b8/wotw_seedgen/loc_data.csv) lists 22 map shards, five shard slot upgrades and eight Twillen shard purchases. Collect map shards to earn shared points. Twillen sells eight upgrades to individual talents. Combat shrines unlock five additional builds. Use Y or Tab on the talents page to cycle builds after five seconds out of combat. Seeker selections carry across builds. Older sidecars convert lessons to the first upgrades and clear combat allocations exceeding the new budget. Existing inventory does not grant retroactive points. Slot-specific JSON saves in SandboxSaves are independent of game checkpoints.

Review.cmd -TalentCheck uses a disposable practice copy. It presses Regenerate twice two seconds apart, checks completion, then opens the native menu with five test points and captures a screenshot. The synthetic points are confined to that copy. All live reviews use ShadowPlay with the existing Alt+F9 shortcut. Keep the game focused and let the script start and stop recording. The two casts refresh one benefit instead of stacking it.

Review.cmd -ShopCheck extends the recorded test through Twillen. It adds 1,000 Spirit Light with the debugger grant and verifies that buying the first lesson and Ember Edge leaves 750 more than the starting balance. The original video stays in Videos and a verified copy is saved as review.mp4 in the run folder.

With talents enabled, visit Twillen for lessons and variants. With talents off, use LS or F7 at Twillen for variants. Use LS or F7 in Inventory to switch owned variants for free. LB and RB change tabs, up and down choose an entry, A previews a price and A confirms. B cancels. Each weapon requires its base skill. The four offers cost 150, 250, 350 and 450 Spirit Light and require 0, 2, 4 and 6 distinct ore finds respectively. These are initial balance values.

## New Game

Select a local empty slot to choose Easy, Normal or Hard alongside Talents, Elemental weapons and Randomizer. Press Start Game to commit the difficulty in standard mode. In Randomizer mode, edit the seed with digits or the D-pad and use LB / RB to move among World, Logic tricks, Headers, Presets, Parameters, Map and Controls. Enable a header to show its settings. Numeric seeds run from 0 to 999999999. On the Seed row press RB or E to enter exact text including leading zeroes, up to 32 characters. Use A to add a character, LB to erase, RB to accept or B to cancel. A physical keyboard can type directly. The first implementation targets local single-world play.

On World, choose Spawn and press A to browse. Left and right change regions, up and down change locations and LB or RB jumps a page. A confirms and B cancels. Quick picks include the original start, random teleporter and fully random modes. The other 25 groups list the 302 anchors with coordinates and no `nospawn` restriction in the installed areas file.

The Presets page reads the six installed world presets. A applies one to the current settings, including inherited headers, tricks and parameter values. Other tabs show the result and allow further changes. Undo last preset restores the previous logic, spawn, headers, parameters and tricks, including edits to those fields made since applying the preset. The menu remembers up to 16 applications until the slot is closed.

Some starts cannot generate a route under the selected logic. Spawn support enables the existing `better_random_spawn`, `teleporters` and `tp_refill` headers. These open some paths, shuffle teleporter activations and refill health and energy at wells. No logic change is automatic. Try another location or a different logic level if generation still fails.

Before Tempest Fang was added, for seed 12345 with talents, weapons and Spawn support enabled, the installed generator produced all 47 expansion rewards at each tested start. 296 starts generated on Moki. The six remaining West Hollow starts generated on Gorlek. These were HollowDrainMiddle, RockPuzzle, PastRockPuzzleDoor, FarLeftRoom, SubmergedPlatform and AboveJumppad. These tests check generation and the requested start in the output, not route completion.

Map and Controls save 22 client preferences inside the new world's `settings.json`. These include the minimap, filters, map pan speed, icon transparency, camera shake, swim inversion, auto aim, mouse steering and controller support. Disabling the logic filter in World also turns off starting on that filter. These preferences stay separate from the seed and the installed randomizer profile.

The launcher stays running until the game exits. Each randomized slot keeps its own seed, settings, save and talent data in build/phase1/runtime/Practice/Worlds. WorldSession is a working directory for the loaded client. Standard mode uses Practice/SandboxSaves. From Standard.cmd a randomized slot can look empty. Selecting it offers Resume or New game in another slot, which selects a free slot without overwriting the save.

This build uses installed randomizer client 39be8fac and seedgen d94ecfc9. The offline event receiver needs Python 3 and a local install of pyzmq. From Expansion run `python -m pip install --only-binary=:all: --target build/ipc-tools pyzmq==27.1.0` once. WorldEvents.py receives local notifications on the launcher's loopback port until Ori exits. For a new seed in an active randomized session, it requests load_new_game_source and an empty get_uberstates read. The reply confirms the client processed the queue. It does not validate seed contents. WorldEventsTests.py exercises the protocol without connecting to Ori.

With talents enabled the generator removes all 31 shards and five slot upgrades before it calculates reachability. It adds 22 individual talent points and five build slots. The eight shop shards and the quest shard do not increase the point budget. Enabling elemental weapons adds 21 independent rewards to the same shuffle. The generator assigns each reward a name and a bonus map icon. Shops can carry them too. With the randomizer active, Twillen retains his shuffled inventory. Press LS or F7 there for the expansion workshop. New campaigns use custom integer states 50 through 97. Reward version 3 appends Tempest Fang at 97 without renumbering existing rewards. Campaigns created before reward version 2 retain their original placements and boolean states. Those older seeds may still require disabled shards.

Review.cmd -SetupCheck sends Menu Select through the game's slot input on a disposable empty slot, exercises difficulty, seed editing, region selection, preset application and undo, map and control preferences, captures PNGs and a ShadowPlay clip, then checks cancellation left the slot empty.

Run GenesisTests.exe --seed-test from the runtime directory to verify 20 local generations covering all four logic difficulties, repeated seeds, mod toggles and selected headers. Review.cmd -GenerateCheck exercises seed 12345 through the New Game menu. Use Review.cmd -WorldCheck -GeneratedRun followed by the printed review folder name to start that seed in a fresh test directory. This second check grants Spirit Edge to the disposable test character to break Spirit Light containers. It moves the player to BelowLupoEX, AboveDoorKS and BossPathEX and verifies a build slot, a talent point and Tempest Fang. Both tests record with ShadowPlay.

### Recorded campaign checks

Run these separately from Expansion. Each uses a fresh review directory and leaves the original ShadowPlay video in Videos. The launcher checks the source practice save hash after capture.

- `Review.cmd -StandardCheck` chooses Hard with talents on and elemental weapons off. It checks the difficulty reported by the game and the new slot's expansion settings.
- `Review.cmd -LiveCheck` runs the preloaded launcher in a disposable WorldSession. It checks that the original process stays alive, the requested seed is acknowledged, map and camera preferences apply, the save stays in the chosen slot and the shuffled rewards work. It records the menu and gameplay in one ShadowPlay clip.
- `Review.cmd -HandoffCheck` starts seed 12345 from the combined menu. It records both sides of the automatic restart and checks a build slot, a point and a weapon at their shuffled locations.
- `Review.cmd -ResumeRun review-YYYYMMDD-HHMMSS-fff` takes the folder name printed by a successful handoff. It copies that test world into another disposable run, resumes it and checks the rewards and saved seed without visiting the pickups again.
- `Review.cmd -PickupCheck` streams the 22 standard shard locations and moves the disposable character onto each pickup. The timeline reports whether the point was awarded and whether a shard entered the inventory. This checks collection, not route accessibility.
