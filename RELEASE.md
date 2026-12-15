# Installing Pokémon Expeditions Kanto

The latest packaged release is v0.94 Public Beta. The current source contains later changes intended for the next release, not yet included in that package. Player distribution is a BPS patch with credits and checksums. A patch is not legal clearance for the underlying content; see [rights and attribution](RIGHTS.md).

## Required base

Use an unmodified English Pokémon FireRed revision 0 file obtained and used in accordance with applicable law. No ROM is supplied here.

- Size: `16,777,216 bytes` (16 MiB)
- CRC32: `DD88761C`
- SHA-1: `41cb23d8dccc8ebd7c649cd8fbb58eeace6e2fdc`
- LeafGreen, FireRed revision 1, translations and previously patched files are not supported bases.

## Apply the patch

1. Back up any ROM and battery save you already use.
2. Use a BPS-compatible patcher such as [Floating IPS](https://github.com/Sir-Walrus/Flips). Select the release `.bps`, the clean base, and a separate output file. Each patch is complete: never apply it over an older Expeditions build.
3. Do not bypass a source-checksum error. Verify the base hash instead.
4. If using the complete release package, compare the output SHA-256 with `target.sha256` in its `manifest.json`.
5. Open the patched output in a GBA emulator. A new game gives a clean starting point.

### Updating an existing game

Save compatibility starts with v1.0. Earlier beta saves are not supported by the v1.0 release; start a new game. Before v1.0, Studio may reuse explicitly retired species and Pokédex slots. When publishing v1.0, set `saveCompatibility.baselineEstablished` to `true` and `saveCompatibility.allowPreReleaseSlotReuse` to `false` in `studio-project.json`. After that baseline, assigned species and saved Pokédex IDs must remain stable.

Keep an untouched backup of your battery save (`.sav`). Copy the save beside the newly patched ROM with the same filename stem, or use your emulator’s battery-save import option. Load it through **CONTINUE**. Do not carry an emulator save state between builds. Compatibility is not guaranteed for every old save or emulator.

The local development build has been tested with mGBA 0.10.5. This does not imply certification of every emulator or device.

## Preview scope

The existing v0.94 package includes the Route 13 ferry landing and coastal connections, town colour updates, and Omatops’ back sprite and party icon. Its packaged instructions describe that version.

The current source additionally has finished front sprites, back sprites, party icons and shiny palettes for all eleven custom Pokémon/forms. It uses the 295-native-Pokémon completion requirement described in [the README](README.md#completion-and-rewards). These changes await a new release package.

Targeted in-game tests have covered custom abilities, including switching and double battles; normal and shiny custom Pokémon sprites and icons; and native Pokédex completion and habitat rewards, including full bags, repeat claims and saving/reloading. These checks do not replace a fresh full playthrough of the final packaged build.

Patch Disc distribution and Porygon3 acquisition remain unavailable and are not promised for v1.0. The final release build, patch verification and release notes still need to be prepared.

If you can identify missing creators, contact Dee Kariyawasam through the project release page or repository issues. Do not upload ROMs or personal saves with reports.

## Reporting problems

Report problems through the [PokéCommunity thread](https://www.pokecommunity.com/threads/pokemon-expeditions-kanto-v0-94.544551/) or [repository issues](https://github.com/dkariyawasam/Project_IndiKa/issues). Include the patch version, emulator/device, location, steps to reproduce, expected and actual behaviour, and a screenshot if useful. Mention whether the game was started fresh or continued from an older version.

## Maintainer packaging

Build with `make COMPARE=0` and review the resulting game. Use Floating IPS to create a BPS patch from the required clean base and the reviewed build. Apply the patch to a separate copy of the base and verify that the output matches the reviewed ROM byte-for-byte.

Package only the BPS patch, current instructions, checksums and complete credits, including [the confirmed asset credits](CREDITS.md). Do not include ROMs, saves or emulator states. Prepare a fresh versioned staging directory. Record the source commit, base/target/patch checksums, build and patch verification results, known limitations and save guidance. Keep earlier packages unchanged, and label source-only changes as upcoming until their patch is published.
