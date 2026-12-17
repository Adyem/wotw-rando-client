# Genesis roadmap

[Gameplay guide](README.md) · [Patch notes](PATCH_NOTES.md) · [Development guide](Expansion/README.md)

These are open tasks for Genesis. The [patch notes](PATCH_NOTES.md) cover shipped changes.

## 1. Install and launch Genesis

**Goal** — A player who owns Ori on Steam can download Genesis, install it and click Play. They need no compiler, separate randomizer installation or manual Steam configuration.

- [ ] Build a versioned Windows installer from this fork. Include the launcher, mod and required runtime dependencies. Check redistribution rights and include required notices. Read Ori assets from the player's installation.
- [ ] Replace the original randomizer installation checks in `Play.ps1` and `StageWorld.ps1`. Supply compatible seed generation tools, world data, presets, bindings and the event receiver with Genesis. Verify versions before starting a world.
- [ ] Detect Steam and Ori across Steam libraries. Offer a folder picker if detection fails. Explain how to fix unsupported builds and missing dependencies before touching saves.
- [ ] Make Steam setup portable. Preserve existing launch options, keep ordinary Steam Play available for vanilla Ori and remove any machine-specific setup on uninstall.
- [ ] Support updating, repairing and uninstalling Genesis. Preserve worlds, settings and backups. Test moving the install folder and restoring an earlier build.
- [ ] Verify on a clean Windows PC with only Steam and Ori installed. Create and reload a standard world and two randomized worlds with different seeds. Switch between them without restarting and verify each world's items, settings and wheel layout. Launch vanilla Ori after uninstalling.

## 2. Show the active element on ability icons

**Goal** — Players can tell which variant is equipped without opening Affinities.

- [ ] Tint the game's existing ability icons wherever the active ability appears, including the gameplay wheel, bottom-centre HUD, ability picker and Affinities. Cover every ability with variants, including the permanent Torch and Regenerate modes.
- [ ] Use the combat palette consistently. Keep Fire red-orange, Light gold, Frost icy blue and Lightning neon blue. Check that Wind and Umbral are equally distinct. Keep base abilities and the story Torch in their original colors.
- [ ] Update all views when a player confirms a variant, changes a binding, rearranges the wheel or loads another world. Browsing a preview must leave the equipped tint unchanged.
- [ ] Keep selection, combat lock, locked abilities and the unnamed reserved slot readable. Avoid recoloring shared textures, unrelated icons or vanilla gameplay.
- [ ] Capture side-by-side screenshots for base and elemental variants on light and dark backgrounds. Include rebinding, switching back to base and loading a second save.

## 3. Randomizer settings and templates

See the [New World menu design](Expansion/docs/RandomizerSettings.md) for controller behavior, example screens and template defaults.

- [ ] Put related options in submenus at the bottom of New World settings. Keep Launch Fragments, the total on the map and the number required together. Remove the separate Parameters tab once all its settings have a home.
- [ ] Let players save, name, preview, apply and edit reusable world templates without carrying over the seed or progress.
- [ ] Ship community-informed starter templates. Check current player preferences and test each template before release.
- [ ] Test controller navigation, conflicting settings, template upgrades and isolation between saves.

## 4. Release checks

- [ ] Recheck the [shutdown fault](Expansion/docs/Compatibility.md) in both vanilla Ori and Genesis. Verify a normal process exit and successful relaunch after saving.
- [ ] Make the disposable review launcher clearly identify test sessions. Explain how to return to Genesis if world creation is unavailable. Provide a screenshot-only test option when ShadowPlay is unavailable.
- [ ] Run offline suites and recorded gameplay checks in batches. Publish the tested installer with its own [patch note](patch-notes/) and update the [index](PATCH_NOTES.md).

## Later gameplay work

- [ ] Prototype Shield and review its place on the wheel, its unlock path and its interactions with talents and affinities.
- [ ] Test one Glades quest, guardian and boss replay, including retry behavior and first-clear rewards.
- [ ] Prove that a new room can load, appear on the map, restore a checkpoint and return the player safely to the existing world. See the [implementation plan](Expansion/IMPLEMENTATION_PLAN.md).
