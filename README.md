# Procedural RPG

A source-only, single-player Unreal Engine RPG prototype. The project targets Unreal Engine 5.9, released December 10, 2026. See [Epic's release announcement](https://www.unrealengine.com/news/unreal-engine-5-9-is-now-available).

## Current state

The repository was empty at inspection. This initial slice adds a C++ game module, a generated top-down world, keyboard and click movement, character selection, d20 checks, a basic encounter loop, dialogue choices, regional reputation, progression, inventory, a merchant and optional simplified survival needs. All visuals use engine primitives. No external services or AI accounts are required.

The implementation has source-layout checks and Unreal automation tests. The development host did not have an installed Unreal Engine or Visual Studio toolchain, so compilation and in-editor play have not yet been verified.

## Setup

1. Install Unreal Engine 5.9 through Epic Games Launcher and a Visual Studio C++ toolchain supported by that engine. Include the Windows SDK and Game development with C++ workload.
2. Clone this repository and open `ProceduralRPG.uproject`. If prompted, generate project files and build the editor target.
3. Open the project and press Play in the default map. The runtime game mode creates the prototype scene. Use a standalone game session for the intended single-player flow.

No content assets are committed. The scene uses engine-provided basic shapes and the engine Entry map. If a local engine installation lacks those assets or the Entry map, install the corresponding engine content before running.

## Controls

| Input | Action |
| --- | --- |
| WASD / left click | Move on the ground plane |
| 1–8, C, R | Select ancestry, cycle class, or randomize the initial build before the first action |
| E | Speak near the cylindrical warden marker or open merchant interaction near the cube |
| 1 / 2 | Resolve the warden dialogue |
| Space | Attempt the nearby cone-marked encounter |
| Q | Use the ancestry ability once per rest |
| I, arrow keys, V | Select an item, move it in the grid, or rotate it |
| G / X | Equip or consume the selected item, or discard it |
| B / T | Buy a tonic or repair the selected item while near the merchant |
| Z | Rest near the warden |
| H | Toggle simplified survival needs |
| N | Generate a new world while retaining the character |

The 6 by 4 inventory uses rectangular item footprints, rejects overlap and out-of-bounds placement, and automatically finds space for purchases. A working blade adds a bonus to attack checks and loses durability on each attempt. Tonics restore health. The HUD shows selected inventory items and nearby encounter names.

## Rules and architecture

- `Source/ProceduralRPG/Public/RpgRules.h` and `Private/RpgRules.cpp` hold character data, attribute modifiers, class training, grid placement, XP and deterministic region generation.
- `RpgRuntime` contains the pawn, controller, game mode, scene generation and HUD. The game mode owns the world seed and region graph.
- Checks roll 1–20 plus an attribute modifier and applicable training against a difficulty. Ancestry and class affect starting attributes. Class training and a level-two attack bonus provide early progression.
- Four connected regions have biome, danger, settlement and faction records. The starting region has low danger. Other regions receive seeded biome and danger values, and encounter markers reflect the local biome or road.
- Dialogue is authored and deterministic in structure. Persuasion uses a d20 check. Reputation changes are recorded per faction.
- The current survival prototype uses a single needs meter. It increases every 30 seconds when enabled and eventually costs health. Rest clears it.

## Verification

Run `python Scripts/validate_project.py` for lightweight metadata and layout checks. With Unreal installed, build the `ProceduralRPGEditor` target and run the `ProceduralRPG` automation tests from Session Frontend or the editor automation interface. Test movement, dialogue, encounter resolution, inventory placement, merchant purchases and regeneration in Play In Editor.

## Roadmap

See [the implementation plan](Docs/Plan.md) for the vertical slice, milestones and technical risks.
