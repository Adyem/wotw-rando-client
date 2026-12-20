# Genesis roadmap

[Gameplay guide](README.md) · [Patch notes](PATCH_NOTES.md) · [Development guide](Expansion/README.md)

These are open tasks for Genesis. The [patch notes](PATCH_NOTES.md) cover shipped changes.

## 1. Local development

Use the [local launch scripts](README.md#build-and-launch). The installer and automatic updates are on hold.

## 2. Show## 2. Show the active element on ability icons

**Goal** — Players can tell which variant is equipped without opening Affinities.

- [ ] Tint the game's existing ability icons wherever the active ability appears, including the gameplay wheel, bottom-centre HUD, ability picker and Affinities. Cover every ability with variants, including the permanent Torch and Regenerate modes.
- [ ] Use the combat palette consistently. Keep Fire red-orange, Light gold, Frost icy blue and Lightning neon blue. Check that Wind and Umbral are equally distinct. Keep base abilities and the story Torch in their original colors.
- [ ] Update all views when a player confirms a variant, changes a binding, rearranges the wheel or loads another world. Browsing a preview must leave the equipped tint unchanged.
- [ ] Keep selection, combat lock, locked abilities and the unnamed reserved slot readable. Avoid recoloring shared textures, unrelated icons or vanilla gameplay.
- [ ] Capture side-by-side screenshots for base and elemental variants on light and dark backgrounds. Include rebinding, switching back to base and loading a second save.

## 3. Randomizer settings and templates

See the [New World menu design](Expansion/docs/RandomizerSettings.md) for controller behavior, example screens and template defaults.

- [x] Put related options in submenus at the bottom of New World settings. Keep Launch Fragments, the total on the map and the number required together. Remove the separate Parameters tab once all its settings have a home.
- [x] Let players save, name, preview, apply and edit reusable world templates without carrying over the seed or progress.
- [ ] Ship community-informed starter templates. Check current player preferences and test each template before release.
- [ ] Test controller navigation, conflicting settings, template upgrades and isolation between saves.

## 4. Release checks

- [ ] Recheck the [shutdown fault](Expansion/docs/Compatibility.md) in both vanilla Ori and Genesis. Verify a normal process exit and successful relaunch after saving.
- [ ] Make the disposable review launcher clearly identify test sessions. Explain how to return to Genesis if world creation is unavailable. Provide a screenshot-only test option when ShadowPlay is unavailable.
- [ ] Run offline suites and recorded gameplay checks in batches.

## Later gameplay work

The Glades quest, guardian and new room are deferred. The quest prototype is disabled in both builds. Existing progress stays readable.

- [ ] Verify Shield on a disposable save. Buy it from Twillen for 100 Spirit Light, place it alongside Torch, check Launch stays reserved and reload the slot. On a new seed, collect a variant before the base ability and verify both survive switching worlds.
- [ ] Inspect the animated shell on light and dark terrain. Check instant midair casts, grounded Light charging, Lightning energy, Frost slow tint and Umbral weakening. In the debugger, check Fire and confirm Wind damage and knockback happen together at break or expiry. Check sounds with and without Spirit Star and Regenerate unlocked.
- [ ] Test one Glades quest, guardian and boss replay, including retry behavior and first-clear rewards.
- [ ] Prove that a new room can load, appear on the map, restore a checkpoint and return the player safely to the existing world. See the [implementation plan](Expansion/IMPLEMENTATION_PLAN.md).
