# Genesis expansion

The Git checkout at the parent directory is the project root. Open **Design Document.url** there for the [live design](https://docs.google.com/document/d/1cxn73kDT4AY99eUfBJTVo0aCNgqsDLEtkAsd6EKsGtc/edit). The text in design is a snapshot from 15 December 2026.

[Implementation plan](IMPLEMENTATION_PLAN.md) | [Local compatibility audit](docs/Compatibility.md)

Run `Expansion\build.cmd` from the repository root on this PC. It uses Visual Studio 2022 Community, clang-cl and vcpkg. Install the Visual Studio C++ desktop tools with ATL, CMake and Ninja. Use a bootstrapped vcpkg Git checkout under .tools/vcpkg2 or set VCPKG_ROOT before building. Expansion/vcpkg.json pins the three loader dependencies to the tested registry baseline. The first setup needs network access. Output goes to Expansion/build/phase1/runtime. The root CMake project is the full upstream randomizer. Use the expansion build for Genesis.

## Combat lock

New worlds default to **Combat lock** on. Older saves also use On. Switch it off during world creation to allow changes at any time and hide the red glow.

An enemy targeting Ori within 18 metres, an active combat shrine, a visible boss health bar or damage dealt or taken locks changes for five seconds of gameplay after the last signal. Pausing freezes the countdown. You can inspect talents and affinities and rebind X, Y and B on the ability wheel. Equipped variants, Regenerate modes, talent allocations and build selection stay fixed. In Affinities, light grey means owned and dark grey means locked.

## Skulls

Open **Skulls** above **Start game** when creating either kind of world. Move with the D-pad and use A to switch each modifier on or off. B returns to setup with the draft choices intact. The damage preview shows the combined skull multipliers before talents and native difficulty adjustments. All twelve choices are optional and default to off.

Continue shows a read-only list of active skulls. The debugger's **Skulls** row is the only editor after creation. Its changes save immediately to the selected world's expansion progress file. A saved override with every skull off takes precedence over the original campaign choices.

| Skull | Effect |
|---|---|
| Titan | Ordinary enemies spawn with +10% to +400% health. Bosses keep their normal health. |
| Wrath | Regular enemies deal +10% to +400% damage to Ori. |
| Colossus | Bosses and enemies spawned during a boss fight gain +10% to +400% health. |
| Fury | Bosses and enemies spawned during a boss fight deal +10% to +400% damage to Ori. |
| Famine | Health and energy refill pickups grant half their usual amount. |
| Hollow | Blocks Regenerate, including the debugger's queued cast. |
| Eclipse | Hides enemy health bars. |
| Resistance | A direct weapon hit of the same element within three seconds deals 25% less damage to that foe. |
| Blood Pact | Ori deals 50% more damage to enemies and takes double damage. With Wrath at +50%, enemy hits deal triple damage. |
| Frenzy | Crabs, jumping mantises and lizard groups use 20% shorter attack cooldowns. |
| Volatile | A slain enemy leaves a warning ring. After one second the blast deals 10 base damage within three units. |
| Iron | After death, return to the last Spirit Well saved in this world. Until the first well, use ordinary checkpoints. |

The native boss category and the active boss bar determine which pair applies at spawn. Damage follows the attacker's classification, even if a later phase hides the bar. Combat lock can be off. Enemies already present before the fight keep their regular classification. Older saves keep their existing skull choices with both boss modifiers off.

Skulls do not change the seed generator's route assumptions. Recovery restrictions and increased damage may make a generated route harder than its logic rating suggests.

Use `Review.cmd -SkullCheck` for the recorded persistence scenario. It creates a disposable Hard world with all four adjustable skulls, replaces Titan with Famine and adjusts Wrath, Colossus and Fury through the debugger, returns to the title screen, then selects Continue in the same process. It checks the resulting modifiers in the Continue panel, gameplay and saved progress, and compares the untouched slot's save hash. Inspect `SkullSetup.png`, `SkullDebug.png`, `Continue1.png` and `review.mp4` in the run's WorldSession folder. This scenario checks selection and persistence. Individual combat effects require gameplay checks.

Run `Review.cmd -EncounterCheck` to visit the Hornbug arena and activate a combat shrine on a disposable copy. The recording checks the native boss bar and shrine state alongside the combat lock. This is separate from the shrine reward test.

### Tracing enemy health

Run `ctest --test-dir build/unified -R "HealthLifecycle|NativeHealthPaths" --output-on-failure` from Expansion after building GenesisTests. HealthLifecycle replays spawn, update and reset sequences with the mod's scaling code. NativeHealthPaths uses llvm-objdump to read the supported local Steam copy without launching it. It skips if the copy or tool is missing.

The supported build calculates health inside `ScaleVitals` without directly calling `ScaleHealthBasedOnGameDifficulty`. Genesis applies skull bonuses after the native spawn writes, with a fallback on enemy updates. Damage resolution does not apply health scaling.

For a local randomized run, search `build/phase1/runtime/Practice/WorldSession/modloader_log.csv` for `HPTrace`. Follow one `id` in frame order. A pooled object may appear in multiple waves under the same ID. The first observation includes the object name. Health pairs show current and maximum HP.

- Compare `spawn-before`, `native-scale`, `spawn-after` and `skull health`. The last entry reads back the result after Genesis applies the multiplier. A missing native event only means that call was not observed.
- Check `source`, `mask` and `factor` for settings that loaded late. An `update` with `spawnSeen=false` means the live check saw the enemy before a recorded placeholder spawn.
- Look for `SetMaxHealth`, reset events or a changed maximum before the first hit. A changed maximum alone cannot identify the writer. `damage-result` records the first positive damage and HP at callback time, which may precede the final health update.

The trace suppresses identical updates and limits repeated changes to 24 entries per tracked object. For example, a 24 HP enemy with Titan at +100% should start at 48 HP and have 36 HP left after a single hit dealing 12 actual damage.

## Headless regression checks

Run `Expansion\Headless.cmd` for one offline pass, or double-click `Expansion\WatchTests.cmd` to run immediately and repeat after stable edits under `Expansion\src` or to top-level expansion code and configuration. Ctrl+C stops the watcher. Generated files under build and play do not trigger it. Run a fresh pass manually after upstream project or asset changes.

The runner rebuilds the combined client with installed dependencies, then runs CTest without opening Ori, sending input, starting ShadowPlay or reading player saves. It needs the local build tools, Python with the existing IPC dependencies and the installed randomizer seed generator. It uses synthetic saves and generated seeds under the build directory.

- GenesisRules covers regeneration and recasts, effects, loadouts, forge costs, talent budgets, refunds, branch navigation, slot detection and progress migration. It saves and reloads a full 27-point allocation, verifies legacy shrine credit and simulates a failed progress write in a temporary directory.
- WorldModeTransitions checks conditional randomizer event handlers. CampaignRouting checks all ten launcher slots and malformed requests. SeedRefresh checks acknowledgment ordering with a simulated client.
- SeedMatrix generates 26 configurations, including three Utility Twillen worlds, two with goals set through Headers and one with Fragment Overflow. WorldIsolation regenerates seeds 12345 and 67897, uses the shared gameplay reward function, checks six alternating progress restores and tests 12 combinations of feature toggles and reward versions. It also simulates Twillen’s Triple Jump slot reward flag. Only seed 12345 should unlock Radiant Hammer, exactly once, with no change to talent progress. Actual shop interaction and payment require a live game test.
- MenuCatalog compares the compiled New Game menu against the installed generator's logic levels, tricks, header files, parameter defaults and presets. It checks the arguments produced by adjusting options. SeedMatrix also checks repeated numeric and text seeds across the full generated file, allowing only the order of the 32 independent group 27 assignments to vary.

Read `build\unified\headless\status.txt` for the latest result. The same directory contains build.log, results.log and JUnit results.xml. A failed build, failed suite, missing suite, skipped test or stale report yields a nonzero exit code. Check status.txt first if compilation fails before CTest can replace an older report.

If a pickup cannot be saved, keep the world open until the retry succeeds. The game retains the map point, shrine point or ore discovery in memory, retries while playing and attempts a final save when leaving the world. Persistent disk errors or quitting before a successful write can still lose unsaved rewards. Shop purchases and talent edits roll back immediately if their save fails.

For three hours of offline checks, run `Expansion\Headless.cmd --minutes 180 --interval 120`. Each cycle adds eight worlds using one new seed. It generates each combination of talents and elements twice with different display preferences and checks that the rewards and door mappings agree. For shuffled doors it validates the two linked actions for every mapping before comparing records.

The paired worlds collect rewards in opposite orders. The test reloads progress after each pickup and checks that reading the same flags again grants nothing. It then switches between partial saves and empty worlds using the same numeric seed and verifies each slot's inventory, talents and skulls. This exercises the shared progress code with simulated pickup flags.

Read `build\unified\headless\soak-status.txt` for the end time and run folder. That folder contains `history.tsv`, per-cycle reports and any failed extra cases. Create an empty `stop.flag` in the run folder to stop after the current cycle. Earlier failures stay in the totals even if later cycles pass.

- RewardReachability runs after SeedMatrix succeeds. It matches each shuffled expansion reward against the installed location table, its exact trigger in the final game seed, the named placement in the generator report and the set of locations reachable under generator logic. Repeated settings and paired worlds count separately. This does not simulate platforming, purchases or combat in Unity. For fixed Utility Twillen offers the generator omits preassigned locations from its spoiler. The check compares prices against the installed header, verifies each grant and checks that all eight slots share the same access rule as the reachable Wingclip slot.

### Combat measurements

Recorded arsenal checks write `combat.csv` beside `timeline.csv` in the disposable session. Each row covers a direct weapon hit. The damage columns distinguish the original amount, individual multipliers, the modified amount before practice caps, the amount sent to the game and the damage it accepted. Force and stun columns describe inputs to the game. The stationary target suppresses knockback. Life and energy columns measure the change immediately around the talent reward.

`Review.cmd -Unified -BowTargets` requires accepted quick and charged hits for Spirit Arc and all four elemental variants. Each charged shot switches affinity in flight. The tester checks that the projectile keeps its original affinity and that the new selection survives impact. It waits out earlier marks except for the intended Radiant follow-up.

`Review.cmd -BowTalents` runs the same ten shots in the combined client with five Spirit Arc talents and five general Offense talents. It checks the combined damage multiplier and stun sent to the game. Tempest and Frost use the longer range. The other three bows use the shorter range. The check measures distance between Ori and the target at impact.

`Review.cmd -Unified -SentryCheck` tests all five Sentries against live enemies with Steady Hand and Crossfire. It requires uncapped hits on both sides of the 5 m threshold across the batch. The report checks the talent multiplier separately from enemy debuffs.

Use `Review.cmd -RegenCheck` to record 36 casts in the sand practice area. Each of the six modes starts once at quarter health and once at full health. The tester presses the assigned ability button during the first animation's tail and again after the second animation ends. It checks all three charge and release sequences, allows up to 150 ms for recasts after the previous animation ends or the fresh press arrives, and checks that only Fire and Radiant increase health on the unmodified practice build.

Spirit Star offers Ember Star (Frenzy), Ice Star (crystals), Volt Star (Storm Tempo) and Dusk Star (Veil). Blaze offers Wildfire (Frenzy), Ice Bloom (crystals), Sunburst (seal) and Eclipse (Veil). Bind the base ability to activate its five-point branch. Spirit Star can trigger bonuses on its outward and returning hits. Blaze triggers them on direct hits only. The native burn cannot repeatedly earn energy or apply more seals.

Use `Review.cmd -MeleeTalents` to check 13 Spirit Edge and Spirit Smash hits with talents active. Each weapon breaks the other's ready Light seal. The tester multiplies the breaking weapon's native damage by 4 for Edge or 2.5 for Smash and compares it with an unsealed hit. It checks the damage display separately from health loss, which includes Frost Edge and Frost Hammer follow-up damage. Ten additional takes compare base Spirit Star and Blaze to their eight variants with branch and general bonuses active.

Use `Review.cmd -SpikeTalents` to test taps and holds with the five spear variants. Holding the attack button until the spear leaves Ori's hand counts as a charged throw for talents. The tester swaps affinity in flight and checks the original hit, impact affinity and restored selection. It measures damage and stun at 3.5 m and 8 m. The floating number covers the direct hit. Glacier's delayed blast counts separately toward health lost.

Use `Review.cmd -SealCheck` to compare sword and hammer hits with both cross-weapon seal breaks. The report checks native damage, health lost and the amount sent to the floating text. The `native` column includes bonuses before the seal multiplier in `seal`.

The offline CombatMeasurements suite tests the report reader against synthetic data. It cannot establish native damage, animation timing, displacement or actual stun duration.

Use the recorded checks below for native save loading, actual pickups, input handling, animation timing, particles and menu appearance. Headless checks do not run the Unity game.

## Running the local development build

### Switching worlds in one session

Run **WorldPreview.cmd** with Ori closed to try the combined client. Each launch makes a fresh copy of the practice saves in a new review folder. Progress stays in that copy. The preview does not take control of the game or start recording. **Launch.cmd** and **Practice.cmd** use the combined client by default when built. They keep progress in the normal practice folders.

Occupied cards display Vanilla or Randomized below difficulty. Select a world to open Continue, Quick Access and Backup Saves. A transparent, read-only settings list follows the native menu fade. Older saves without expansion metadata show only known settings. A conflict means that both save folders hold a world at that index. Selection is blocked in this case. A standard game uses native save data and disables the randomizer gameplay rules. Randomized games use their own seed metadata, reward version and client settings. Empty slots still use the combined setup screen.

Build the combined client with **build-world.cmd** after the normal expansion build. Use **build-world.cmd compile** for an offline rebuild with installed dependencies. The root manifest no longer requires MIDI. Generated gameplay sources live under build/unified/world-client. Run **WorldPreview.cmd -PrepareOnly** to check copies and runtime DLLs without opening Ori. The two recorded start checks are **Review.cmd -Unified -StandardCheck** and **Review.cmd -Unified -LiveCheck**. Each runs in a separate disposable directory. Use `Review.cmd -ProfilesRun review-YYYYMMDD-HHMMSS-fff` with a successful unified LiveCheck folder to capture the save cards and both Continue screens. Add `-SwitchCheck` to enter vanilla, load the seed 12345 reward version 4 world, check the two saved combat points, Frost Edge and Dusk Burst, then return to vanilla in the same process. The tester stops on a mode or reward mismatch.

### Steam launch options

In Steam, open Ori's Properties, then General, then Launch Options. Save any existing options first. Paste the following line, replacing the example script path with the full path to your checkout's `Expansion\SteamEntry.ps1`. Keep `%command%` literal.

```text
"C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -File "D:\Genesis\Expansion\SteamEntry.ps1" %command%
```

Double-click **Launch.cmd** to start Genesis through Steam app 1057090. Steam passes the installed game path to Genesis. The launcher waits up to 90 seconds for Steam to respond. Outside a pending request, Steam's Play button starts the original game. **Practice.cmd** starts Genesis directly. Restore your previous launch options before moving or deleting the checkout.

### Launcher

With Steam running and Ori closed, double-click **Launch.cmd** here or run `.\Expansion\Play.ps1` from the checkout root. Select an empty local slot to open **Begin a new journey**. Difficulty, Randomizer, Talent trees and Elemental weapons share this screen. Back returns to the slot list without creating a save. For this build the default Steam path is on C:. The script checks the game files, copies the required executable files into Expansion/play and points oriwotw_Data at the installed game data with a directory junction. Do not edit files through that junction. Use Steam normally for the original game.

**Launch.cmd** and **Practice.cmd** preload the randomizer with an empty seed source. Selecting an empty slot opens the options menu. Starting a new randomized world sends the generated seed to the running client. An occupied randomized slot uses the existing seed and settings. The launcher falls back to standard mode when the client or local event receiver dependency is missing.

Return to the title to switch between vanilla and randomized worlds. The combined client applies the selected slot’s settings without closing Ori. **Standard.cmd** starts the vanilla-only client. Installations without the combined build use the previous launcher, which restarts Ori when switching modes.

The startup log should show `Genesis 0.1.10 GameReady`. Use only a local profile. Local campaign files go to Expansion/build/phase1/runtime/Practice/SandboxSaves. Practice.cmd uses the same saves. The diagnostic switch `-LoaderOnly` runs the older loader without the campaign screen and retains its separate runtime/SandboxSaves folder. Account services and settings can still be shared. The build remains experimental. Windows recorded a shutdown fault on both the staged game and the original Steam launch. See docs/Compatibility.md for the observations.

## In-game practice

Use **Original Torch** in the debugger and resume play to pick up the game's opening weapon for comparison. The permanent Torch stays in your loadout. Select the same row again to put the practice copy away.

Run `Review.cmd -TorchBaseline` for the original weapon alone. This uses a disposable save and ShadowPlay. The tester checks what Ori holds, records idle and captures ground and double-jump attacks in sets of one, two and four. It checks each native move number, ground or air state and effect event. A final single strike measures the target's health loss. The recording, screenshots and `timeline.csv` are in the run's `WorldSession` folder. Take numbers 0–2 are ground, 3–5 are aerial and 6 is impact.

Run `Review.cmd -PickerCheck` for a shorter recorded pass through list navigation, simulated stick aiming, cancellation, moving Launch and placing Torch. The test then opens the gameplay wheel three times and verifies the visible position and selection of Spirit Smash in slots 4, 3 and 11.

Run `Review.cmd -WheelCheck` to check the permanent unlock, slot reservation, swapping, radial binding and equipped affinities. The tester verifies Continue on the copied save, tries the base Torch and its four variants, then compares the original Torch and runs the permanent Torch through the ground, aerial and impact checks.

With elemental weapons enabled, cycle a weapon in the debugger to try the entries marked **Debug only**. These last until you change the selection or reload the world. The regular Affinities page, Twillen, randomizer and saved equipment support 37 regular variants. The ability wheel still binds the base weapon.

| Weapon | Debug only |
| --- | --- |
| Spirit Edge | Tempest Fang |
| Spike | Dawn Spike, Gale Spike |
| Sentry | Dawn Sentry, Tempest Sentry |
| Spirit Smash | Dusk Maul, Gale Maul |
| Spirit Arc | Dusk Arc, Tempest Arc |
| Light Burst | Volt Burst, Gale Burst |
| Spirit Star | Gale Star, Dawn Star |
| Blaze | Volt Blaze, Gale Blaze |

Run `Review.cmd -DebugVariantsCheck` on a disposable practice copy to record all 15 against the stationary target. The test checks a native hit, the elemental response and the swing or tinted layers. Inspect the Debug screenshots and timeline alongside the recording.

With Steam running and Ori closed, double-click **Practice.cmd** in Expansion after building. This starts the staged game with its own local practice slot directory. Stay signed out of Microsoft cloud services. Use only a disposable campaign. The current local test is slot 2 in Inkwater Marsh.

The debugger is a full-page overlay in the paused Map, Shards and Inventory menu. With elemental weapons enabled, RB from Inventory opens Affinities and the next RB opens the debugger. Click the right stick to open the debugger directly. F6 is the keyboard shortcut while in the menu. The former side panel and its function-key actions have been removed.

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

Grant all skills queues the grant until player control returns. The two Ancestral Light upgrades affect damage. Retain a pre-grant save for baseline measurements. Original sword mode resets only the affinity and its effects. In practice, assigning Regenerate on the ability wheel routes its button to the selected elemental cast. The debugger shows the assigned slot and last cast. Wind casts for free. Other modes charge the normal healing cost. All six modes may be cast at full health. Base, Fire, Radiant and Frost restore health. Regeneration uses the native charge and release states, with a temporary tint on live effects. Base leaves the original colors intact. Fire uses a soft amber-red tint. Automated reviews capture the first charge for each element. The Radiant sword seal has a hollow amber glow and one short pulse when it becomes ready after three seconds. Lower Current energy separately to measure energy gain.

The debugger includes two simulated targets, a timer toggle, the training orb, a next-swing capture and screenshots. Training time can advance independently while gameplay is paused. The first debugger view is captured automatically. Only automated reviews and manually armed swing captures append to SwingSamples.csv. Screenshots, SwingSamples.csv and SandboxSaves are under Expansion/build/phase1/runtime/Practice. The debugger's 10 damage test value is independent of Spirit Edge's measured base damage. The four equipment names are a profile readout. The full loadout editor is still a browser prototype. Seeker and combat allocation are available in the in-game talent screen.

## Browser practice build

Open [Genesis.html](Genesis.html) locally to try loadouts, attacks, talent allocation and a hidden discovery. See [the implementation ledger](docs/Progress.md) for verified scope, experimental launch instructions, open risks and remaining design work. The native practice DLL is separate from the default build.

## Checking two randomized worlds

Use the combined client and run each recording separately. Close the disposable game between recordings. Keep the two review folder names printed by the first two commands.

1. `Review.cmd -Unified -LiveCheck` generates seed 12345 on Normal with talents, the minimap and 95% camera shake.
2. `Review.cmd -Unified -LiveCheck -SecondSeed` generates seed 67897 on Hard with talents and the minimap off and 65% camera shake. The same location (58674|43033) awards Dusk Burst in the first world and Umbral Edge in the second.
3. `Review.cmd -ProfilesRun FIRST_FOLDER -SwitchCheck -SecondRun SECOND_FOLDER` copies the two saves into separate slots. It plays vanilla, first seed, second seed, first seed, second seed and vanilla in one process. It compares each parsed seed with its generated file, checks the active settings file and runtime minimap, camera shake, difficulty and mod options, then checks all 52 expansion reward flags and the restored unlocks. Look in the new review folder under `WorldSession` for the recording, Continue screenshots and log.

### Randomized Twillen purchase

Run `Review.cmd -ProfilesRun FIRST_FOLDER -SwitchCheck -VendorCheck` on a separate copy of the first recording. It reads the price from the generated seed, loads vanilla and then seed 12345, grants practice currency and visits Twillen in West Hollow. It starts the interaction only if Ori can interact with Twillen. If the shop fails to open, check the last interaction log and the recording for dialogue. The test records the NPC stock count, available offers and grid size, then checks that Triple Jump is offered before selecting that slot. It invokes purchase completion after checking affordability and checks the wallet, all 52 reward flags, the two existing combat points, Radiant Hammer ownership and absence of the Triple Jump shard. It does not exercise holding the controller button to confirm.

Use `Review.cmd -UtilityCheck` for a new disposable seed 12345 with Utility Twillen enabled. The tester selects the header in New Game, checks all five prices, the 27-point budget and Water Breath, then saves a checkpoint. Close the practice copy and use `Review.cmd -UtilityCheck -ProfilesRun review-YYYYMMDD-HHMMSS-fff` with that run's folder name. The second test copies the checkpoint, purchases the 100 Spirit Light talent point in the Vitality slot, checks all 52 flags, switches to vanilla and reloads the randomized slot. It requires the same wallet balance after payment, one point and no Vitality shard. Like the Radiant Hammer check, this calls the native purchase completion method after checking affordability.

Inspect `WorldSession/TwillenRandom.png` for the item name, description and price. Older seeds without descriptions emit a warning and can only verify the purchase. Generate a fresh first recording to review the new description.

## ShadowPlay move review

Close Ori and stop any manual recording first. Leave Steam and the NVIDIA overlay running. Double-click `Expansion\Review.cmd`. The launcher checks the configured Alt+F9 shortcut and uses the existing capture and audio settings. It needs ffprobe on PATH. Leave the game in front and avoid controller input. Escape stops the test. Allow the console to finish writing the report before closing it.

Each run copies practice slot 2 into its own slot 1 and checks the source hash after recording. Use `Review.cmd -Slot 0` for practice slot 1. The original ShadowPlay file stays in Videos. Open `build\phase1\runtime\review-...\review.html` beside its MP4. Select a row to loop the take with the original on the right. Adjust the time offset if the clock differs from the video. The report uses one-based take numbers. Raw timeline events are zero-based.

Any successful weapon hit before Luminous Seal is ready restarts its timer, including hits from a different element. Once ready, the breaking hit determines the multiplier on the native damage total including bonuses. Hammer breaks deal 2.5× damage and emit a light burst. Other weapons deal 4× damage. A damaging gust or crystal burst counts as a hit from its originating weapon. Applying a debuff without damage does not. Swapping affinity preserves marks on living enemies.

Lightning weapons deal 95% base damage. Edge, Arc and Star gain 7.5% of that reduced damage per Tempo stack, up to 30%. Spike and Hammer gain speed instead. Storm Sentry slows Tempo decay while firing. In standard and shuffled worlds Volt Arc, Dusk Sentry and Ember Star inherit the slots of Tempest Arc, Tempest Sentry and Gale Star. Previously owned slots stay unlocked. Frost Edge occupies a fifth sword slot. In standard play it requires Spirit Edge, eight ore discoveries and 550 Spirit Light. Existing randomized worlds retain their original placements. Generate a new world with elemental weapons enabled to include Frost Edge.

Debug-only Wind weapons send one gust from Ori when an attack misses and a visible enemy is in range. A direct hit suppresses the gust. Tempest Sentry keeps its targeting range bonus. Gust range is 9.2 m for most weapons and 7.36 m for Spirit Arc. Lingering Element extends those distances to 11.5 m and 9.2 m respectively. The search checks up to four nearby enemies in order of distance. A wall blocks targeting.

Frost crystals grow from solid surfaces or form a double-ended shard in open air. The two shapes use the same burst timing, damage and slow for a given weapon. Use `Review.cmd -WindCheck` for the crystal comparison and Wind hit and miss tests.

Frost Hammer, Glacier Spike, Frost Arc and Frost Sentry plant ice at the impact point. The crystal grows, brightens before detonation and breaks into fragments. Enemies can leave the area before the burst. The movement penalty reduces short movement steps by 35% for two seconds. Large jumps in position are skipped to avoid pulling an enemy back after a teleport.

Use `Review.cmd -RadiantCheck` to compare Radiant Edge, Radiant Hammer, Radiant Arc and both Dawn Burst throws on a second background.

In the debugger, select **Practice enemy** and close the menu. Leave room to the right of Ori. The stationary red mantis appears after the game loads its source scene in the background. The copy has 100,000 health and its own damage dealers and behavior tree are disabled. The debugger shows its hit count. Select the same row to remove it. Moving more than 45 game units away or returning to the title also removes it.

Use `Review.cmd -Unified -BowTargets` to test the combined client on a disposable save. Ori stays in the sand for all ten quick and charged shots. The test checks target position, damage, Storm Tempo, Frenzy, crystals, seal application and consumption, then removes the target. Without `-Unified`, the same test uses the standalone practice build.

Use `Review.cmd -BowCheck` for a quick and charged shot with Spirit Arc and each of its four variants. Both shot types apply the equipped element. Charge still affects native damage and charge-specific talents. The tester checks the game's release flag for each shot and requires a crystal on both Frost Arc impacts.

Use `Review.cmd -BurstCheck` for ten Light Burst throws. Each pair tests a quick tap and a full hold. The tester checks the native orb’s Bashable flag at impact and requires a crystal for Glacier Burst. Ember applies Frenzy, Dawn applies a Radiant seal and Dusk applies Veil.

Use `Review.cmd -ArsenalCheck` for 41 ground comparisons on an open ledge. Each group starts with the original move and then cycles through four affinities. Frost Edge is an additional sword take after the sentries. Hammer and Spike area effects and Frost Arc require a separate gameplay event. The tester aims bow and spear along the ledge. It logs the native visual layers it sees in `timeline.csv`. Review the video for color and timing, especially for the brief flight between release and impact.

Use `Review.cmd -SentryCheck` to look for nearby enemies and record all five sentries firing. This test restores player health and caps direct sentry damage in the disposable session. It retries at another site if a new turret fails to fire or deal damage. Frost also requires a crystal. Check `slow-applied` and `frost-slow` in the timeline separately to distinguish a crystal burst from a successful slow. The in-game camera and target movement can still put a shot out of frame.

The 35 takes cover single, three and five sword inputs on the ground and in the air for Original, Ember, Radiant and Umbral, then original Regenerate and six practice modes, then four live enemy trials. Five airborne inputs use a double jump. The tester records actual ground and air swing counts and requires a heal completion event. It caps direct sword hits at one damage during enemy trials so a target can survive the seal delay. Enemy availability and camera framing depend on the copied checkpoint. A missing mark, missed hit or missing Radiant ready pulse needs another take. Use `Review.cmd -Retry` to replay the four long aerial takes, heals and enemy checks. Observed events still need visual review.

## Talent and weapon practice

Use Practice.cmd and open the debugger from the big menu. Grant all skills, choose an affinity for each weapon and enable Talent mode. Open Shards to view talents. LB and RB change game screens. Press Up from the first talent row to choose a branch. Press Up again to choose Offense, Utility, Movement or Seeker. Left and Right move within the focused row. Down or A enters the selection. Each tree remembers its last branch. A allocates a point for free or refunds one for 50 Spirit Light. The fee applies to all four trees. Gold choices are owned, cyan choices are available and dim choices are locked. The footer explains the current restriction or cost. B closes the menu.

Run `Review.cmd -Unified -TalentCheck` to record three consecutive Fire Regeneration casts, spend a shared point, check that a required talent cannot be refunded, refund the new choice for 50 Spirit Light, switch weapon branches and visit all four tabs. The same disposable run then turns off weapon affinities, allocates Quick Start, Tailwind and Wake, checks the remaining budget and selects Radiant Regenerate from Inventory. The tester simulates menu button presses. Copied-save trials select the occupied card directly and capture Continue0.png. Use `Review.cmd -SetupCheck` separately to inspect new game settings on an empty slot. It captures the branch and tree selectors alongside the recording.

Offense lists General, Spirit Edge, Spirit Arc, Spirit Smash, Spike, Sentry, Spirit Star and Blaze. Utility lists General and Regenerate. Movement lists General, Double Jump, Dash, Bash, Grapple and Launch. Each has 15 single-rank choices and a five-point limit. One choice in every previous tier is required. Only one capstone can be active per branch. Weapon, Regenerate and Launch bonuses follow the hotbar. General bonuses apply across skills. Resilience in General Utility reduces incoming damage by 15%. Old weapon allocations in the same position now give Firm Grip. Double Jump, Bash, Dash and Grapple use the latest talented move's first-hit window. Grapple triggers on a fling. Active choices retain their old indices when loading earlier saves. Seeker spends its own points, one per three distinct ore finds for the first four points. Choose any four of the [eight Seeker talents](../README.md#seeker) in one branch. Secret replaces Map Sense and takes priority over Show secrets in talent worlds. Click the left stick or press F7 on the map for learned reports. Saves with Hazard Sense selected receive Magnet in the same slot.

The 27 shared points cover 27 of 240 combat choices (11.25%). Offense has eight branches with 120 choices. Movement has six branches with 90 choices. Utility has two branches with 30 choices. Each branch allows five of 15 choices (33%), including at most one capstone. A spread of 12 Offense, 6 Utility and 9 Movement spends all 27. Seeker’s four separate choices do not use this budget. The upstream [location list](https://github.com/ori-community/wotw-seedgen/blob/d94ecfc999eb0e16ffcbafac071ca13f6f0ee6b8/wotw_seedgen/loc_data.csv) lists 22 map shards, five shard slot upgrades and eight Twillen shard purchases. Each map shard and each first-time combat shrine reward adds one shared combat point. Twillen sells eight upgrades to individual talents. Seeker still uses only exploration points. Schema 12 keeps the active talent choices and credits recorded shrine rewards, including those from randomized seeds. Inactive presets are dropped on save. Back up your progress before switching if you want to keep those presets. Slot-specific JSON saves in SandboxSaves are independent of game checkpoints.

With elemental weapons off, 47 talents use alternate effects. Tailwind grants 0.1 energy for horizontal or downward Launch. Updraft covers upward Launch. With weapons enabled, Tailwind extends active Storm Tempo by 0.6 seconds.

`Review.cmd -Unified -TalentCheck` uses a disposable practice copy. It presses Regenerate again as soon as the first Fire benefit begins and once more after the second animation ends. It checks all three completions, requires the buffered cast within 150 ms of the first completion, then opens the native menu with five test points and captures a screenshot. The synthetic points are confined to that copy. All live reviews use ShadowPlay with the existing Alt+F9 shortcut. Keep the game focused and let the script start and stop recording. The casts refresh one benefit instead of stacking it.

`Review.cmd -Unified -ShopCheck` adds 1,000 Spirit Light to a disposable save and buys Follow Through and Ember Edge. It checks repeat purchases, simulates seven ore discoveries, then an eighth, cancels and reopens the offer, and buys Frost Edge without buying the three intervening variants. A second 1,000 Spirit Light grant funds Volt Star and Eclipse, with a final net gain of 400 Spirit Light. It clears the in-memory mod progress, reloads the progress file and checks the lesson, point allocation, owned variants and equipment. It then checks free swaps and locked choices. After a paid transaction the mod requests a native checkpoint once the menus are closed and Ori is safe. Run `Review.cmd -ShopReloadRun review-YYYYMMDD-HHMMSS-fff` with the completed unified shop run ID after closing the practice game. It copies both save files to a separate test directory and checks the wallet, purchases and equipped variant in a fresh process before granting any abilities. The recording and screenshots are in the run's WorldSession folder.

With talents enabled, visit Twillen for lessons and variants. With talents off, use LS or F7 at Twillen for variants. From Inventory press RB twice to reach Affinities through the Ability Wheel. With talents or elemental weapons enabled, Regenerate has its own row once you learn it. Base comes with the skill. Buy variants at Twillen in standard worlds or find them in newly randomized worlds with elemental variants enabled. Press Up from the first weapon to reach Regenerate. Press A to save the mode for this world. Switching ends the current aura. Older saves without variant ownership default to Base. Debugger changes last for this visit only. Move vertically between weapons and horizontally between variants. Grey choices are locked. A equips an unlocked choice for free. LB and RB change screens. At Twillen, LB and RB change shop tabs, up and down choose an entry, A previews a price and A confirms. B cancels. Each weapon requires its base skill. The first four offers cost 150, 250, 350 and 450 Spirit Light and require 0, 2, 4 and 6 distinct ore finds respectively. Spirit Edge also has a fifth offer for 550 Spirit Light after 8 ore finds. You can buy any offer whose requirements you meet without buying earlier entries. These are initial balance values.

In randomized worlds, the optional util_twillen header reserves five of the 27 talent points for Twillen at the original shard prices of 100, 200, 300, 300 and 400 Spirit Light. Water Breath still costs 375. With talents off, the installed header supplies its five original shards. When combining this option with Moki or Gorlek presets, open Parameters and switch off Twillen sells ore under Black Market first. That offer and Water Breath need the same slot. Opher can still sell keystones.

The combined client uses the installed crescent icon for a talent point and the corresponding weapon wheel icon for a variant. This applies to visible shop offers with a matching expansion description and the default question mark. The client keeps seed-specific icons and the hidden and locked entries. It refreshes older Radiant descriptions for the breaking weapon rule without editing saved seeds.

Bind Regenerate on the ability wheel to activate its talents. The Talents screen flags choices that need another mode. Kindling requires Fire, Permafrost requires Frost, Conductor requires Lightning and Sunbeam requires Radiant. Radiant heals on release without an aura, so Protective Aura and Afterglow stay inactive. Changing modes ends the aura early and does not trigger Afterglow. In worlds with elemental weapons turned off, Affinities lists all six base effects and energy gains for comparison.

## New Game

Select a local empty slot to choose Easy, Normal or Hard alongside Talents, Elemental weapons and Randomizer. Press Start Game to commit the difficulty in standard mode. In Randomizer mode, edit the seed with digits or the D-pad and use LB / RB to move among World, Logic tricks, Headers, Presets, Parameters, Map and Controls. Enable a header to show its settings. Numeric seeds run from 0 to 999999999. On the Seed row press RB or E to enter exact text including leading zeroes, up to 32 characters. Use A to add a character, LB to erase, RB to accept or B to cancel. A physical keyboard can type directly. The first implementation targets local single-world play.

Before writing a new world, the launcher checks the generator's recorded seed, session type, logic filter, spawn, difficulty, doors, goals, tricks, headers and parameter overrides against the selected options. A mismatch stops the launch and is recorded in `generator.log`. Continue lists the completion goals over multiple lines and shows relic counts or chances per area.

In the combined client, Fragment Overflow uses the Overflow talent in General Utility when talents are enabled. Its normal hit bonus still applies. With the header on, either type of fragment also refills both life and energy. Without talents, equip the Overflow shard as usual.

`Review.cmd -FragmentCheck` generates a disposable seed 12345 with Fragment Overflow. The test visits six pickups, including two points spent on Gather and Overflow. It checks a life fragment before allocation, both kinds after allocation and a final life fragment after refunding Overflow.

Use `Review.cmd -GoalCheck` to create a disposable world with Wisps, Trees, Quests and a 99% relic chance. This scenario checks the selected goals in the saved seed. Run `Review.cmd -ProfilesRun review-YYYYMMDD-HHMMSS-fff` with that run's ID to capture its Continue panel alongside a vanilla slot. The separate `-Unified -LiveCheck` scenario exercises known reward locations with the default goals.

On World, choose Spawn and press A to browse. Left and right change regions, up and down change locations and LB or RB jumps a page. A confirms and B cancels. Quick picks include the original start, random teleporter and fully random modes. The other 25 groups list the 302 anchors with coordinates and no `nospawn` restriction in the installed areas file.

The Presets page reads the six installed world presets. A applies one to the current settings, including inherited headers, tricks and parameter values. Other tabs show the result and allow further changes. Undo last preset restores the previous logic, spawn, headers, parameters and tricks, including edits to those fields made since applying the preset. The menu remembers up to 16 applications until the slot is closed.

Some starts cannot generate a route under the selected logic. Spawn support enables the existing `better_random_spawn`, `teleporters` and `tp_refill` headers. These open some paths, shuffle teleporter activations and refill health and energy at wells. No logic change is automatic. Try another location or a different logic level if generation still fails.

Before Tempest Fang was added, for seed 12345 with talents, weapons and Spawn support enabled, the installed generator produced all 47 expansion rewards at each tested start. 296 starts generated on Moki. The six remaining West Hollow starts generated on Gorlek. These were HollowDrainMiddle, RockPuzzle, PastRockPuzzleDoor, FarLeftRoom, SubmergedPlatform and AboveJumppad. These tests check generation and the requested start in the output, not route completion.

Map and Controls save 22 client preferences inside the new world's `settings.json`. These include the minimap, filters, map pan speed, icon transparency, camera shake, swim inversion, auto aim, mouse steering and controller support. Disabling the logic filter in World also turns off starting on that filter. These preferences stay separate from the seed and the installed randomizer profile.

The launcher stays running until the game exits. Each randomized slot keeps its own seed, settings, save and talent data in build/phase1/runtime/Practice/Worlds. WorldSession is a working directory for the loaded client. Standard mode uses Practice/SandboxSaves. From Standard.cmd a randomized slot can look empty. Selecting it directs the legacy launcher to the existing randomized world without opening new game settings.

This build uses installed randomizer client 39be8fac and seedgen d94ecfc9. The offline event receiver needs Python 3 and a local install of pyzmq. From Expansion run `python -m pip install --only-binary=:all: --target build/ipc-tools pyzmq==27.1.0` once. WorldEvents.py receives local notifications on the launcher's loopback port until Ori exits. For a new seed in an active randomized session, it requests load_new_game_source and an empty get_uberstates read. The reply confirms the client processed the queue. It does not validate seed contents. WorldEventsTests.py exercises the protocol without connecting to Ori.

With talents enabled the generator removes all 31 shards and five slot upgrades before it calculates reachability. It adds 27 individual combat talent points. The eight shop shards and the quest shard do not increase the point budget. Enabling elemental weapons adds 37 variants and the permanent Torch as 38 independent rewards to the same shuffle. The generator assigns each reward a name and a bonus map icon. Shops can carry them too. With the randomizer active, Twillen retains his shuffled inventory. Press LS or F7 there for the expansion workshop. New campaigns use custom integer states 33 through 97. Reward version 6 adds the four Torch variants at 33 through 36 and the permanent Torch at 37. Reward version 5 adds Spirit Star and Blaze at 38 through 45. Existing seeds retain their original placements. Reward version 4 uses 46 through 49 for the four Light Burst variants. Reward version 3 appends the fifth sword slot (now Frost Edge) at 97 without renumbering existing rewards. Campaigns created before reward version 2 retain their original placements and boolean states. Those older seeds may still require disabled shards.

Review.cmd -SetupCheck sends Menu Select through the game's slot input on a disposable empty slot, exercises difficulty, seed editing, region selection, preset application and undo, map and control preferences, captures PNGs and a ShadowPlay clip, then checks cancellation left the slot empty.

Run GenesisTests.exe --seed-test from the runtime directory to verify 20 local generations covering all four logic difficulties, repeated seeds, mod toggles and selected headers. Review.cmd -GenerateCheck exercises seed 12345 through the New Game menu. Use Review.cmd -WorldCheck -GeneratedRun followed by the printed review folder name to start that seed in a fresh test directory. For reward version 4, the second check visits UpperReach.MiddleLeftKS, HowlsDen.AboveDoorKS, MidnightBurrows.RightKS and WoodsMain.RightKS to verify two combat points, Frost Edge and Dusk Burst. Both tests record with ShadowPlay.

### Recorded campaign checks

Run these separately from Expansion. Each uses a fresh review directory and leaves the original ShadowPlay video in Videos. The launcher checks the source practice save hash after capture.

- `Review.cmd -StandardCheck` chooses Hard with talents on and elemental weapons off. It checks the difficulty reported by the game and the new slot's expansion settings.
- `Review.cmd -LiveCheck` runs the preloaded launcher in a disposable WorldSession. It checks that the original process stays alive, the requested seed is acknowledged, map and camera preferences apply, the save stays in the chosen slot and the shuffled rewards work. It records the menu and gameplay in one ShadowPlay clip.
- `Review.cmd -HandoffCheck` starts seed 12345 from the combined menu. It records both sides of the automatic restart and checks two combat points and a weapon at their shuffled locations.
- `Review.cmd -ResumeRun review-YYYYMMDD-HHMMSS-fff` takes the folder name printed by a successful handoff. It copies that test world into another disposable run, resumes it and checks the rewards and saved seed without visiting the pickups again.
- `Review.cmd -ShrineCheck` streams each of the five combat shrine scenes in the combined client. It reveals the native reward and invokes its pickup handler twice per shrine. The test requires five combat points, zero Seeker points and no change to the original shard slot count. It spends the points across five combat branches, then reloads and verifies all five allocations. It bypasses the arena fights and victory timelines.
- `Review.cmd -Unified -PickupCheck` streams the 22 standard shard locations on a disposable save with talents enabled. Each pickup must add exactly one unspent point and leave the original shard absent and unequipped. The tester then reloads the talent progress file and compares the full set of pickup IDs. The test teleports between sites, so route accessibility requires separate verification. Omit `-Unified` for the standalone practice build.
