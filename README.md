# Action Roguelike — Unreal Engine C++ Gameplay Prototype

A personal third-person action gameplay prototype developed with Unreal Engine 5.6, C++, and Blueprints.

The project brings together a reusable action framework with timed buffs and debuffs, attributes and resource consumption, projectile abilities, enemy AI, world interactions, and a data-oriented pickup system built to handle thousands of instances. C++ handles core gameplay behavior, while Blueprints configure abilities and presentation.

**Stack:** Unreal Engine 5.6 · C++ · Blueprints · Enhanced Input · Gameplay Tags · Behavior Trees / Blackboard · EQS · Niagara · MetaSounds · Instanced Static Meshes · Unreal Insights

**Status:** In active development. The latest milestone adds buffs and debuffs to the action framework: timed, periodic, and stackable effects that communicate through Gameplay Tag events, including burning damage over time and stuns triggered by burst damage.

## Gameplay

- **Third-person character:** camera-relative movement, mouse look, jumping, and sprinting using Enhanced Input. Sprinting switches to a sprint animation, plays pooled Niagara effects on both hands, and runs a looping MetaSounds hover sound.
- **Projectile abilities:** a damaging magic projectile, a black hole that attracts physics objects, and a projectile that teleports its owner after a delay.
- **Buffs and debuffs:** the magic projectile sets its target on fire, dealing damage every second for three seconds; each extra hit adds a stack that multiplies the damage and refreshes the duration. Minions fire the same projectile, so the player can burn too. Ranged minions are stunned for 2.5 seconds when hits less than a second apart add up to 20 damage: they stop moving, their Behavior Tree pauses, and a stun animation plays. The player can be stunned by a test zone in the map: movement stops, sprinting is cancelled and other actions are blocked, a stun animation and sound play, and a sound mix modifier changes the game's audio until the stun wears off.
- **Attributes and resources:** health, maximum health, movement speed, a speed multiplier, and Rage gained from receiving damage. Actions can require and consume attribute resources. Attribute values are edited per Blueprint, with C++ defaults for players and monsters.
- **Enemy AI:** Behavior Tree / Blackboard assets with C++ ranged-attack tasks, distance and line-of-sight checks, a custom EQS target context, and a low-health branch where enemies flee and heal themselves.
- **World interactions:** target selection weighted by distance and view direction, an interaction interface, animated chests, explosive physics barrels, and a lever that spawns a batch of coins.
- **Coin pickups:** thousands of coins placed at random points on the NavMesh and collected by walking close to them, with a MetaSounds pickup sound.
- **Feedback and UI:** casting animations, Niagara effects, audio, a hit-flash overlay on damaged characters, a crosshair, and a health widget.

## Code to Explore

| Area | What to look for | Entry point |
| --- | --- | --- |
| Action framework | Per-owner `UObject` actions, Blueprint-overridable start/stop behavior, cooldowns, granted/blocked tags, resource costs, cancellation of running actions when a newly granted tag blocks them, and explicit garbage marking of removed actions | [RogueAction](Source/ActionRoguelike/ActionSystem/RogueAction.h), [RogueActionSystemComponent](Source/ActionRoguelike/ActionSystem/RogueActionSystemComponent.cpp) |
| Buffs & debuffs | Effects that start when granted, expire on a duration timer, and run a Blueprint-overridable periodic tick. Granting an effect class the owner already has adds a stack, and each effect decides whether stacking refreshes its duration. Examples: a Blueprint burning effect whose damage scales with stack count, a C++-only monster stun configured in its constructor, and a permanent Overwhelm effect that listens to Health changes and sums damage from hits less than a second apart | [RogueActionEffect](Source/ActionRoguelike/ActionSystem/RogueActionEffect.cpp), [RogueActionEffect_Overwhelm](Source/ActionRoguelike/ActionSystem/RogueActionEffect_Overwhelm.cpp), [RogueActionEffect_StunMonster](Source/ActionRoguelike/ActionSystem/RogueActionEffect_StunMonster.cpp) |
| Attribute system | AttributeSet inheritance, base values and additive modifiers, reflection-based tag lookup, post-change rules, and instanced attribute sets edited inline in Blueprints (`EditInlineNew` + `Instanced`) with per-class C++ defaults | [RogueAttributeSet](Source/ActionRoguelike/ActionSystem/RogueAttributeSet.h), [attribute application](Source/ActionRoguelike/ActionSystem/RogueAttributeSet.cpp) |
| Event-driven updates | Native C++ attribute listeners; Blueprint callback registration, removal, and expired-binding cleanup; and a Blueprint-assignable delegate broadcast on every Gameplay Tag change. Tag listeners use hierarchical matching, so sub-tags such as `StatusEffect.Stunned.KnockedDown` trigger the same reactions | [RogueActionSystemComponent](Source/ActionRoguelike/ActionSystem/RogueActionSystemComponent.h) |
| Projectile casting | Animation/effect timing, camera-to-muzzle aim adjustment, configurable projectile classes, and an on-hit effect granted to any target that has an action component | [RogueAction_ProjectileAttack](Source/ActionRoguelike/ActionSystem/RogueAction_ProjectileAttack.cpp), [projectile implementations](Source/ActionRoguelike/Projectiles) |
| Animation | A C++ `UAnimInstance` base class that subscribes to Gameplay Tag change events, instead of polling every frame, to drive sprint and stunned states in the Animation Blueprint | [RogueAnimInstance](Source/ActionRoguelike/Animation/RogueAnimInstance.cpp) |
| Hit feedback | An overlay material driven by Custom Primitive Data: C++ writes the hit time once, and the material computes the fade on the GPU | [RoguePlayerCharacter](Source/ActionRoguelike/Player/RoguePlayerCharacter.cpp), [RogueAICharacter](Source/ActionRoguelike/AI/RogueAICharacter.cpp) |
| Enemy behavior | Blackboard target data, a range/line-of-sight service, ranged attacks, a low-health decorator, EQS context provision, and a stun reaction that disables movement, pauses the Behavior Tree through its `UBrainComponent`, and plays a montage | [AI source](Source/ActionRoguelike/AI), [RogueAICharacter](Source/ActionRoguelike/AI/RogueAICharacter.cpp), [AI assets](Content/ActionRoguelike/AI) |
| Interaction | Collision queries, weighted target selection, and C++/Blueprint interface dispatch | [RogueInteractionComponent](Source/ActionRoguelike/Player/RogueInteractionComponent.cpp), [RogueInteractionInterface](Source/ActionRoguelike/Core/RogueInteractionInterface.h) |
| Data-oriented pickups | A `UTickableWorldSubsystem` that stores coins in parallel arrays instead of actors, a cache-friendly distance pass, batched Instanced Static Mesh updates with stable instance IDs, and a single MetaSound driven by a trigger parameter | [RogueCoinPickupSubsystem](Source/ActionRoguelike/Pickup/RogueCoinPickupSubsystem.cpp) |
| Project settings | A `UDeveloperSettings` class exposed in Project Settings, with soft asset references that load asynchronously | [RogueDeveloperSettings](Source/ActionRoguelike/Core/RogueDeveloperSettings.h) |

### How the systems connect

The character forwards ability input to `URogueActionSystemComponent`. The component finds the matching action by Gameplay Tag and asks `CanStart()` to check running state, cooldown, blocked tags, and every configured resource cost. On success, the action starts and consumes its resources before its ability-specific behavior continues.

The same component owns an AttributeSet and routes attribute changes through a shared API. Each `FRogueAttribute` evaluates to `Base + Modifier`; the AttributeSet applies rules such as health clamping and synchronizing movement speed. Native and Blueprint listeners then receive the attribute tag and old/new values.

Buffs and debuffs are actions too. `GrantAction` starts an effect immediately; if the owner already has an effect of that class, it adds a stack to the existing effect instead of creating a second instance. While active, effects grant Gameplay Tags, and the component broadcasts every tag change through `GameplayTagUpdated`. The AnimInstance, the player Blueprint, and the AI character react to those events instead of polling, and a newly granted tag also stops any running action that lists it as blocked.

Coins are not actors. `URogueCoinPickupSubsystem` stores their locations, amounts, and mesh instance IDs in parallel arrays and renders all of them with one Instanced Static Mesh. Each tick it checks distances against the coin locations, collects the coins in range, removes them from every array and from the mesh, and triggers the pickup sound once for that frame.

```text
Input → ActionSystemComponent → CanStart → Start action / consume resources
Attribute change → AttributeSet rules → C++ and Blueprint listeners
MaxWalkSpeed = MoveSpeed.GetValue() × MoveSpeedMultiplier.GetValue()
Sprint action → StatusEffect.Sprinting tag → GameplayTagUpdated → AnimInstance → sprint animation
Projectile hit → GrantAction(EffectOnHit) → new effect, or +1 stack and refreshed duration
Effect timers → periodic tick → ApplyDamage(damage × stacks); duration ends → remove + MarkAsGarbage
Health change → Overwhelm (hits < 1 s apart are summed) → ≥ 20 damage → GrantAction(StunMonster)
StatusEffect.Stunned added → GameplayTagUpdated → MOVE_None + Behavior Tree paused + stun montage
Lever → SpawnCoins → AddCoinPickups → arrays + ISM instances (batched)
Tick → distance pass over CoinLocations → remove picked-up coins → MetaSound trigger
```

Blueprints configure individual abilities, input bindings, projectile classes, and presentation on top of the C++ framework.

## Performance & Profiling

The coin system was designed for large counts, then measured and tuned with Unreal Insights:

- **Instrumentation:** `TRACE_CPUPROFILER_EVENT_SCOPE` scopes cover the tick, the distance pass, pickup handling, and adding/removing coins. A `Coins in World` trace counter shows the coin count over time, and the subsystem's tick is also reported under `stat Tickables`.
- **Data layout:** Locations, amounts, and instance IDs live in separate arrays (structure of arrays). The per-frame distance pass reads only the contiguous location array.
- **CPU:** Coins are removed with `RemoveAtSwap` without shrinking instead of `RemoveAt`: constant time per coin and no reallocations. In comparable Unreal Insights captures of lever-spawned coins, the average `RemoveCoinPickup` call dropped from 2.74 µs to 1.20 µs (−56%), and the median from 2.07 µs to about 0.1 µs. Total removal time fell from 8.29 ms to 4.29 ms, even though the second capture removed 18% more coins (3,563 vs. 3,027). Debug drawing and logging are compiled out of the hot path.
- **GPU:** Adding and removing instances triggered Global Distance Field updates, so the coin ISM is excluded from distance field lighting. It also has collision disabled, since pickups use the distance pass.
- **Loading:** The coin mesh and pickup sound are soft references in Project Settings. They load asynchronously when the world begins play, without blocking the game thread.

## Run Locally

### Requirements

- Windows development environment with **Unreal Engine 5.6**.
- **Visual Studio 2022** with the C++ workloads and Windows SDK required by UE 5.6. See [Epic's Visual Studio setup guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.6).

### Open the test map

1. Clone the repository:

   ```sh
   git clone https://github.com/Wan9hLin/ActionRoguelikeGame.git
   ```

2. Right-click `ActionRoguelike.uproject` and select **Generate Visual Studio project files**.
3. Open the generated solution and build the **ActionRoguelikeEditor** target using **Development Editor / Win64**.
4. Open `ActionRoguelike.uproject` in UE 5.6 and allow the initial shader compilation to finish.
5. Open `Content/ActionRoguelike/Maps/P_OpenWorldTestMap` and select **Play** in the editor. This gameplay test map is configured as both the editor startup map and the game default map.

## Controls

The default keyboard/mouse bindings are configured in [IMC_DefaultPlayer](Content/ActionRoguelike/Input/IMC_DefaultPlayer.uasset).

| Input | Action |
| --- | --- |
| W / A / S / D | Move |
| Mouse | Look |
| Space | Jump |
| Hold Left Shift | Sprint |
| Left mouse button | Magic projectile |
| F | Black hole (requires 25 Rage) |
| Q | Teleport projectile |
| E | Interact (chests, levers) |

Rage starts at zero and is gained by taking damage. Build up Rage before trying the black hole ability. To try the coin pickups, interact with the coin lever in the test map and walk through the coins it spawns. To try the status effects, hit a ranged minion with the magic projectile to set it on fire, keep hitting it in quick succession to stun it, or walk into the stun test zone.

## Current Progress

Development has moved from the action and attribute framework through presentation polish (sprint animation, pooled VFX, MetaSounds audio, and hit reactions) and a data-oriented coin pickup system with profiling-driven optimizations to a buff/debuff system built on the action framework. Next up is an enemy spawn system using EQS, DataTables, spawn directors, and Data Assets.

Known limitations:

- Gameplay Tags are not reference-counted yet. If two different effects grant the same tag, the first one to end removes it for both.
- The coin values picked up each frame are added up, but they are not yet credited to the player; that hookup is still a TODO.

## Assets

Character, animation, audio, and VFX content includes third-party assets. The focus of this repository is gameplay programming and C++/Blueprint integration.
