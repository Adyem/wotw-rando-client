# Windows setup prototype

Setup checks for the [Microsoft Visual C++ v14 x64 Redistributable](https://aka.ms/vc14/vc_redist.x64.exe) and Windows tar before downloading the community package. If the runtime is missing or older than the build toolset, install or repair it using Microsoft's installer and retry. Setup leaves Windows script policies unchanged.

Setup offers two launch methods. Rerun Setup and choose **Change launch method** to switch without reinstalling. Both use the same saves, settings and templates.

- **Steam** starts Steam app 1057090 and uses the original community injector. Windows requests administrator permission. Wait for Genesis to confirm startup before opening a save. If you decline or startup fails, close Ori without opening a world.
- **Direct** starts a separate game copy with the startup loader under your current permissions. Keep Steam running. This is also the method used by development builds.

Ordinary Steam Play remains vanilla. Neither release path needs custom Steam launch options.

Setup installs for the current Windows user. Setup and GenesisEvents run with the caller's permissions. The verified 4.45.2 community archive provides the original injector, loader, seed generator, world data and assets. Each launch checks the installed files before opening the save directories.

From the repository root, build the combined client with `Expansion\Headless.cmd`, then run `python -B Expansion/installer/build.py`. The unsigned setup executable goes in `Expansion\build\packaging`. It has not been validated on a clean Windows PC.

Setup verifies Ori for Windows on Steam (build 5845748) and installs in `%LOCALAPPDATA%\Programs\Genesis`. A separate randomizer installation is unnecessary. The Microsoft Store build is unsupported. New installations leave Steam launch options alone. Exit Steam before upgrading from a prototype with an installer-managed launch option.

Rerun setup to repair, restore the previous application version or uninstall. Setup checks the previous build before replacing the current one. Back up `%LOCALAPPDATA%\Genesis\Profiles` separately. Restoring the previous application version leaves profiles unchanged.

## Updates

At startup the installed launcher checks `Expansion/installer/update.json` on the Genesis fork's main branch. The check times out after three seconds. A null stable entry means no release is offered. Players can decline and continue. If they accept, the launcher downloads the installer from this fork's GitHub Releases, verifies its SHA-256 and opens Setup. The installer remains unsigned. The hash detects mismatched downloads but cannot protect against a compromised publishing account.

After testing both launch paths and publishing the exact tested installer under tag `genesis-vA.B.C.D`, set the stable entry to an object containing a four-part `version` and the matching 64-character `sha256`. Use the printed build hash for the uploaded `Genesis-A.B.C.D-Setup.exe`. Leave the index unchanged for commits that do not ship a tested release. Upstream changes require a separate compatibility review and test batch.

For the offline deployment test, put the upstream archive at `Expansion\build\packaging\WotwRando-4.45.2.tar.gz` and run `Expansion\installer\Deployment.Tests.ps1`. The fixture uses a temporary install, a mock Steam profile and the locally installed game files. It never starts Ori.

The developer tests need Python and the compiled GenesisTests executable. The installed game does not need either. The fixture runs the menu, generation, reward and world-switching checks twice, using the staged Steam session and the Direct installation's tools folder. It compares all 38 generated worlds across the two paths. Item spoilers, reward flags, generation arguments and settings must match. Door mapping records may appear in a different order. Every assignment and all other actions must still match.

Before publishing, test installation on clean Windows with only Steam and the supported game present. Start each launch method, create a standard world and two different randomized seeds, then reload them in a different order. Compare each world's settings, pickups, bindings and wheel. Check ordinary Steam Play after uninstalling. Offline checks cannot verify those live transitions.
