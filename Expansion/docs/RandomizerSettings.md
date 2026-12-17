# New World menu design

[Genesis roadmap](../../ROADMAP.md) · Proposed behavior

A player should be able to turn on a feature, tune it and see the result without switching tabs. A returning player should be able to reuse a favorite setup and generate a fresh world.

## Group settings by what the player wants to do

Keep difficulty, the randomizer switch and the main Genesis options visible on the New World screen. When the randomizer is on, put the following selectable rows at the bottom of the settings list, just above **Create world**. Each row opens a submenu and summarizes the current choices. These examples show one possible setup.

| Row | Summary | Controls in the submenu |
| --- | --- | --- |
| Start and logic | Moki · Inkwater Marsh | Logic difficulty, allowed tricks, starting location, safer random starts and starting abilities |
| Goals | All Wisps | Required objectives, relic count or chance and the conditions for reaching Shriek |
| Launch Fragments | 3 required / 5 on map | Enable fragments, set how many appear and how many unlock Launch |
| Items and upgrades | Bonus items on | Item groups, upgrade quantities, shop choices and their requirements |
| Travel and shortcuts | Teleporters off | Teleporter pickups and destinations, quest shortcuts and individual combat skips |
| Templates | First Journey · Modified | Built-in templates, personal templates and Save current settings |

Keep Templates accessible when randomization is off so a saved setup can turn it back on. Hide the other randomizer rows and exclude their values from standard world generation. Preserve the draft if the player switches back before creating the world.

Give every existing parameter a home beside its parent switch. Keep simple toggles inline. Remove the Parameters tab and references to it after verifying that all existing options remain reachable. Keep the existing randomizer presets available as individual adjustments.

## Example interaction

Choose **Launch Fragments** with A. The panel opens with focus on the enable switch.

```text
Launch Fragments

  Use fragments               On
  Fragments on the map      ‹  5  ›
  Required for Launch       ‹  3  ›

  Find any 3 of the 5 fragments to unlock Launch.
  You can leave 2 behind.

  Apply                       Cancel
```

- D-pad Up and Down move between rows. Left and Right change the selected value. A confirms a choice. B cancels the draft and returns focus to the same parent row. Offer equivalent keyboard controls.
- Start at the current generator defaults of 5 placed and 3 required. When disabled, dim the counts, retain them in the draft and omit the fragment rule from generation.
- Require at least one fragment and no more than the total placed. Respect generator limits. If the total drops below the requirement, show both values and explain how to fix them. Block Apply until valid. Never silently change the other value.
- Apply updates the parent summary immediately. Creating a world is the only action that commits its rules to a save. Existing worlds retain their read-only summary and normal Continue menu.

## Save and reuse a setup

1. **Save current settings** captures the complete configuration, including difficulty, skulls, Genesis options, combat lock, logic, goals, spawn, tricks and all related parameters. Offer a suggested name and controller-friendly text entry.
2. Store named templates separately from world saves. Exclude the seed, slot, generated item placements, player progress and debug state. Loading a template preserves any seed explicitly entered for this new world. Otherwise generate a fresh seed at creation.
3. **Preview** lists the changes from the current draft. **Apply** replaces the whole draft, clearing leftover flags from other templates. Offer Undo. Mark subsequent manual changes as **Modified**.
4. Let players rename, duplicate, update and delete personal templates. Confirm overwrite and deletion. Built-ins are read-only and can be copied with **Save as**. Editing a template never changes a world already created from it.
5. Store a schema version and stable setting IDs. Validate before saving and after loading. Explain incompatible or missing options before applying changes. Preserve the original file if migration fails.

## Built-in templates

Start with these candidates. Use the existing Moki, Gorlek and Random Spawn presets where applicable. Keep base-game difficulty separate from randomizer logic. Show both in Preview.

| Template | Starting configuration | Who it suits |
| --- | --- | --- |
| First Journey | Normal difficulty, Moki logic, Marsh start, All Wisps, fragments off | Players learning their first route. The [Ori Randomizer beginner guide](https://wiki.orirando.com/how-to-start/) recommends Moki and All Wisps. |
| New Horizons | Normal difficulty, Moki logic, random teleporter start, safer random starts on, All Wisps, fragments off | Players who want a different opening without increasing traversal difficulty. |
| Advanced Routes | Normal difficulty, Gorlek logic, Marsh start, All Wisps, fragments off | Players comfortable with the [advanced movement expected by Gorlek](https://wiki.orirando.com/seedgen/paths/gorlek/). |
| Fragment Hunt | Normal difficulty, Moki logic, Marsh start, All Wisps, 3 of 5 Launch fragments | Players who want a collection goal with room to skip two locations. |

Only the beginner logic and goal pairing is a direct recommendation here. The other combinations are Genesis proposals. Before shipping, review recent public race settings and player discussions, record sources and dates, and ask players which combinations they actually reuse. Adjust or replace candidates based on that evidence. Avoid popularity labels without usage data.

## Acceptance checks

- [ ] Using only a controller, enable fragments, set 4 required out of 7, apply and reopen. Confirm both the summary and generated settings show 4 of 7. Cancel a later edit and verify nothing changed.
- [ ] Try an invalid requirement, disable fragments and switch randomization off and on. Verify focus, validation messages and generated rules at every step.
- [ ] Save a custom setup, restart Genesis and apply it twice with different seeds. Check equivalent rules, independent item placements and unchanged existing saves.
- [ ] Apply two contrasting templates in sequence. Check that the second clears the first template's flags. Test Undo, duplicate names, an older template and a damaged file.
- [ ] Generate several seeds per built-in template and check reachability, including enough accessible fragments to obtain Launch. Record a controller walkthrough of the grouped settings and template flow.
