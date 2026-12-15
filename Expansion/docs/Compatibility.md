# Steam compatibility audit · 15 December 2026

Steam app 1057090 reports build 5845748. The installation contains oriwotw.exe, UnityPlayer.dll, GameAssembly.dll and oriwotw_Data/il2cpp_data. The game root listing showed no winhttp.dll. The observed GameAssembly.dll SHA-256 is `475827A37396BDFBC6678B8C430F02BCFB6FCAE47162D570266911647A341A89`. This identifies the local file. Play.ps1 also checks the executable, UnityPlayer and IL2CPP metadata against their observed SHA-256 values.

## Reference checkout

The parent checkout at 39be8facb50032c96da73d99b735328b0ebab444. Its LICENSE identifies MIT, copyright 2023 zre. Retain the notice with reused code and inventory dependencies separately.

- README.md describes an opt-in proxy and the -m mod directory option. The argument relies on the loader. Verify Steam preserves the chosen launch mode and check for a pre-existing loader.
- CMakeLists.txt targets C:/moon/randomizer and includes randomizer and test components. Stage a dedicated build under this project before any installation. The existing build tree yielded no Modloader.dll.
- resources/modloader_config.json lists Core, Randomizer and RandomizerTester and fixed bindings. Audit Core dependencies and side effects before selecting modules. Reject unsupported builds before loading.
- First milestone requires two launches using a disposable campaign. Record expansion initialization and title label, then confirm normal Steam launch without expansion behavior. See the Phase 1 observations below.


## Phase 1 observations

The local fork and GitHub main were fast-forwarded by 20 commits to upstream 39be8facb50032c96da73d99b735328b0ebab444. The expansion builds from Expansion/CMakeLists.txt. Visual Studio 2022 Community 17.14.16, MSVC 14.44.35207, clang-cl 19.1.7 and the Visual Studio CMake 3.31.6 and Ninja tools produced the x64 Release build. The local vcpkg ports supplied Detours 2025-06-20, nlohmann-json 3.12.0#2 and TCLAP 1.2.5. The local vcpkg tool checkout is untracked.

### Startup and separation

The staged executable loaded the fork's Modloader.dll and Expansion.dll. Module enumeration showed no Core.dll, Randomizer.dll or RandomizerTester.dll. The application reported Unity 2018.4.24f1. The title screen displayed Genesis 0.1.0 after registering with the game's ImGuiManager. The label disappeared as the campaign opened. The ordinary Steam launch used the original installation, showed the original title and loaded none of those modules.

### Local campaign

On this PC the game reported local saves. The development module redirected SaveFileInfo construction to build/phase1/runtime/SandboxSaves. The first visible slots were empty. Normal mode in slot 2 reached the playable world after skipping the prologue. A 12,494 byte saveFile1.uberstate appeared in the sandbox. The 78 original .uberstate files and 66 .bindata files matched their prior SHA-256 hashes. A precautionary copy is in Expansion/build/pre-campaign-backup. These paths are ignored by Git. Keep them if cleaning the build tree. Cloud accounts, settings, achievements, backup restores and shared services are outside the verified isolation scope.

### Open shutdown defect

Windows Application Error 1000 reported 0xc0000374 for the original Steam executable at 09:42:56 local time after Alt+F4 and for the staged build at 09:44:34 after Exit Game. The loader completed detach at 09:44:31. The subsequent campaign session also recorded detach and exited with -1073740940. This establishes a shared symptom only. The underlying fault is unresolved. The upstream Core module explicitly terminates the process after shutdown. The development module calls the normal quit handler and detaches without forcing termination. Do not treat successful detach as a clean process exit.

### Shutdown investigation

The debugger stopped on the main thread at the heap error. Windows RtlFreeHeap had been called from UnityPlayer.dll, with UnityPlayer frames below it. The stack shows where corruption was detected. It does not identify which code caused it. No matching public symbol file was found for this Unity build. A separate run without a debugger using -force-gfx-direct and -job-worker-count 4 still exited with 0xC0000374 after the loader detached. Neither option is enabled in the normal development script.

Use the optional -WaitForExit switch on Play.ps1 to record process ID, UTC end time, startup, title submission, loader shutdown and the actual Windows exit code in build/phase1/runtime/last-session.json. A missing milestone or nonzero exit is reported as a failure. The original executable and its Steam launch options remain separate.

### Repeatable title check

From the repository root with Steam running and Ori closed, use `.\Expansion\Play.ps1 -CheckStartup`. Keep the staged window in focus and stay on the title screen. After eight seconds the module requests a normal Unity quit on the next title GUI update. If rendering pauses in the background, bring the window back to the foreground. An ordinary launch leaves the game open for play.

On December 15 the check reached the title, requested quit, and completed loader detach. Windows still returned 0xC0000374. Passing -systemallocator in this trial did not prevent the error. The launch script omits that option. Keep the clean exit milestone open until the process exits normally after a disposable campaign and the original Steam game has been checked again.
