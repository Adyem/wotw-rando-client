# Genesis expansion

The Git checkout at the parent directory is the project root. Open **Design Document.url** there for the [live design](https://docs.google.com/document/d/1cxn73kDT4AY99eUfBJTVo0aCNgqsDLEtkAsd6EKsGtc/edit). The text in design is a snapshot from 15 December 2026.

[Implementation plan](IMPLEMENTATION_PLAN.md) | [Local compatibility audit](docs/Compatibility.md)

Run `Expansion\build.cmd` from the repository root on this PC. It uses Visual Studio 2022 Community, clang-cl and vcpkg. Install the Visual Studio C++ desktop tools with ATL, CMake and Ninja. Use a bootstrapped vcpkg Git checkout under .tools/vcpkg2 or set VCPKG_ROOT before building. Expansion/vcpkg.json pins the three loader dependencies to the tested registry baseline. The first setup needs network access. Output goes to Expansion/build/phase1/runtime. The root CMake project is the full upstream randomizer. Use the expansion build for Genesis.

## Running the local development build

With Steam running, use PowerShell from the checkout root and run `.\Expansion\Play.ps1`. For this build the default Steam path is on C:. The script checks the game files, copies the required executable files into Expansion/play and points oriwotw_Data at the installed game data with a directory junction. Do not edit files through that junction. Use Steam normally for the original game.

The title should show Genesis 0.1.0 and Dev build. Use only a local profile. Local campaign files go to Expansion/build/phase1/runtime/SandboxSaves. Account services and settings can still be shared. The build remains experimental. Windows recorded a shutdown fault on both the staged game and the original Steam launch. See docs/Compatibility.md for the observations.

## Practice build

Open [Genesis.html](Genesis.html) locally to try loadouts, attacks, talent allocation and a hidden discovery. See [the implementation ledger](docs/Progress.md) for verified scope, experimental launch instructions, open risks and remaining design work. The native practice DLL is separate from the default build.
