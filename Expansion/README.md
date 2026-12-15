# Genesis expansion

The Git checkout at the parent directory is the project root. Open **Design Document.url** there for the [live design](https://docs.google.com/document/d/1cxn73kDT4AY99eUfBJTVo0aCNgqsDLEtkAsd6EKsGtc/edit). The text in design is a snapshot from 15 December 2026.

[Implementation plan](IMPLEMENTATION_PLAN.md) | [Local compatibility audit](docs/Compatibility.md)

Run `Expansion\build.cmd` from the repository root on this PC. It uses Visual Studio 2022 Community, clang-cl and vcpkg. Install the Visual Studio C++ desktop tools with ATL, CMake and Ninja. Use a bootstrapped vcpkg Git checkout under .tools/vcpkg2 or set VCPKG_ROOT before building. Expansion/vcpkg.json pins the three loader dependencies to the tested registry baseline. The first setup needs network access. Output goes to Expansion/build/phase1/runtime. The root CMake project is the full upstream randomizer. Use the expansion build for Genesis.

## Running the local development build

With Steam running, use PowerShell from the checkout root and run `.\Expansion\Play.ps1`. For this build the default Steam path is on C:. The script checks the game files, copies the required executable files into Expansion/play and points oriwotw_Data at the installed game data with a directory junction. Do not edit files through that junction. Use Steam normally for the original game.

The title should show Genesis 0.1.0 and Dev build. Use only a local profile. Local campaign files go to Expansion/build/phase1/runtime/SandboxSaves. Account services and settings can still be shared. The build remains experimental. Windows recorded a shutdown fault on both the staged game and the original Steam launch. See docs/Compatibility.md for the observations.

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

Grant all skills queues the grant until player control returns. The two Ancestral Light upgrades affect damage. Retain a pre-grant save for baseline measurements. Original sword mode resets only the affinity and its effects. In practice, assigning Regenerate on the ability wheel routes its button to the selected elemental cast. The debugger shows the assigned slot and last cast. The elemental prototype does not charge the original healing cost. All six modes may be cast at full health. Only Fire and Radiant restore health. Regeneration uses the native charge and release states, with a temporary tint on live effects. Base leaves the original colors intact. Fire uses a soft amber-red tint. NativeRegen captures the first charge for each element. The Radiant sword seal has a hollow amber glow and one short pulse when it becomes ready after three seconds. Lower Current energy separately to measure energy gain.

The debugger includes two simulated targets, a timer toggle, the training orb, a next-swing capture and screenshots. Training time can advance independently while gameplay is paused. The first debugger view is captured automatically. Screenshots, SwingSamples.csv and SandboxSaves are under Expansion/build/phase1/runtime/Practice. The debugger's 10 damage test value is independent of Spirit Edge's measured base damage. The four equipment names are a profile readout. The full editor, Seeker tree and talent allocation are still browser prototypes.

## Browser practice build

Open [Genesis.html](Genesis.html) locally to try loadouts, attacks, talent allocation and a hidden discovery. See [the implementation ledger](docs/Progress.md) for verified scope, experimental launch instructions, open risks and remaining design work. The native practice DLL is separate from the default build.
