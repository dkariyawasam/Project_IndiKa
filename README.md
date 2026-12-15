# Pokémon Expeditions Kanto

An unofficial FireRed fan modification about exploration, research and the different ways Pokémon grow. Created by Dee Kariyawasam.

**Public beta; development towards v1.0.** Player releases use BPS patches. No full game ROM or save belongs in a release download. See [installation and release instructions](RELEASE.md) and [rights and attribution](RIGHTS.md). The project is not affiliated with or endorsed by the original rights holders.

## Features

- Open Kanto exploration, with scalable Gym Leader challenges and field tools earned through their trials.
- Three connected storylines: the Gym Leader Trials, Apex investigations, and Giovanni’s Ambition, culminating in Oak’s expedition certificate.
- An Indigo League of four double-battle rounds followed by the rival, and a Rocket League of four single-battle rounds followed by Giovanni once his storyline has been completed.
- Eleven custom Pokémon and forms with front sprites, back sprites, animated party icons and shiny palettes.
- Rare surviving primeval Pokémon and fossil reconstructions assembled from complementary fragments at Cinnabar Lab.
- In-game trades for trade evolutions, plus Blaine’s quiz terminal for Porygon upgrades.
- Pokédex page rewards and nine native habitat rewards. Catching the 295 required native-habitat Pokémon earns the Pokédex diploma and a Field Aide card star; starters and other Non-native Pokémon are optional. Safari forms in the native habitats remain required.
- Two player styles, independent accent colours, and matching blue, rose, or green interface themes.
- A radial menu, an expedition Logbook, an Apex Dossier and an updated regional map.
- Coastal ferry travel between Pallet, Cinnabar, Seafoam, Fuchsia’s shore and Route 13.
- Badge-based Gym teams, class-based ordinary trainer level ranges, and VS Seeker rematches for eligible ordinary trainers.

## Development status

The latest packaged public beta is v0.94. This README describes the current source, which also includes the completed custom Pokémon artwork and the new 295-Pokémon completion rules. Those later changes require a new patch; they are not included in the existing v0.94 package.

The final release pass remains open. Patch Disc distribution and Porygon3 acquisition are unavailable and are not promised for v1.0. See [release scope and current limitations](RELEASE.md#preview-scope).

## Completion and rewards

- **Oak’s expedition certificate:** the finale of your field-aide research and story progression. It is separate from collecting the Pokédex.
- **Pokédex diploma:** catch all 295 required native-habitat Pokémon. The Non-native category remains browsable but has no habitat completion reward or marker.
- **Field Aide card:** separate stars recognise Indigo League victory, native Pokédex completion and Rocket League victory.
- **Habitat rewards:** each of the nine native habitats awards one XL Exp. Candy, once. A full bag leaves the reward available to claim later.

See [project and confirmed asset credits](CREDITS.md). The credits distinguish source-verified artwork from contributor-confirmed adaptations.

## Build from source

See [build dependencies](INSTALL.md). This modified game is built with `make COMPARE=0`; vanilla checksum comparisons are not expected to pass. Full ROMs and emulator data remain local and ignored. The embedded upstream multiboot dependency remains in the source tree as described in [RIGHTS.md](RIGHTS.md).
