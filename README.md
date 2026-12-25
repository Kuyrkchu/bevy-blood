<p align="center">
  <img src="docs/media/bevyblood_banner.jpg" alt="BevyBlood — Effect-driven game engine in Blood" width="100%">
</p>

<p align="center">
  <a href=".github/workflows/ci.yml"><img src="https://img.shields.io/badge/CI-GitHub%20Actions-2088FF?style=flat-square&logo=githubactions&logoColor=white" alt="CI"></a>
  <img src="https://img.shields.io/badge/version-0.2.0-F25F5C?style=flat-square" alt="Version 0.2.0">
  <img src="https://img.shields.io/badge/language-Blood%20(LLVM%2018)-E63956?style=flat-square" alt="Language: Blood">
  <img src="https://img.shields.io/badge/tests-48%2F48%20passing-2EC4B6?style=flat-square" alt="Tests: 48/48 passing">
  <img src="https://img.shields.io/badge/backend-SDL3%20%7C%20Wayland%20%7C%20Headless-38D9FF?style=flat-square" alt="Backend">
  <a href="LICENSE-MIT"><img src="https://img.shields.io/badge/license-MIT%2FApache--2.0-4EA1F3?style=flat-square" alt="License: MIT or Apache-2.0"></a>
</p>

<p align="center">
  <a href="#what-is-bevyblood">About</a> &nbsp;·&nbsp;
  <a href="#visual-showcase">Showcase</a> &nbsp;·&nbsp;
  <a href="#design-goals">Design Goals</a> &nbsp;·&nbsp;
  <a href="#why-bevyblood-beats-vanilla-bevy">Why BevyBlood</a> &nbsp;·&nbsp;
  <a href="#quick-code-taste">Code</a> &nbsp;·&nbsp;
  <a href="#quick-start">Quick Start</a> &nbsp;·&nbsp;
  <a href="#architecture">Architecture</a> &nbsp;·&nbsp;
  <a href="#roadmap">Roadmap</a>
</p>

---

## What is BevyBlood?

**BevyBlood** is a refreshingly simple, data-driven 2D and 3D game engine inspired by **[Bevy Engine](https://bevyengine.org/)**, built from scratch in **[Blood](https://github.com/jkindrix/blood)** (LLVM 18).

It preserves everything developers love about Bevy — generational ECS, archetype bitmasks, plugins, schedules, hierarchy propagation, double-buffered events, and deferred commands — and elevates it with **typed algebraic effects**, **built-in live inspection/profiling**, **3D debug gizmos**, **deterministic time-travel replay**, and **one-key JSON scene snapshots**.

> *Полноценный модульный клон и развитие **Bevy Engine** на языке **Blood** с маскотом, алгебраическими эффектами, встроенным инспектором/профайлером, 3D-гизмо, детерминированным реплеем, wireframe-режимом, Fresnel rim-lighting и экспортом сцены в JSON.*

<br>

<table>
  <tr>
    <td width="190" align="center" valign="middle">
      <img src="docs/media/bevyblood_mascot.jpg" alt="BevyBlood Mascot — Origami Phoenix with Cyan Blood Crystal" width="168">
      <br>
      <sub><b>Meet Ember</b> — the BevyBlood mascot</sub>
    </td>
    <td valign="middle">
      <h3>Meet the BevyBlood Mascot</h3>
      Inspired by Bevy's iconic origami birds, BevyBlood's emblem pairs a faceted <b>crimson-coral phoenix</b> with a glowing <b>electric-cyan crystal drop</b> at its core — symbolizing Blood's algebraic effects powering every frame, physics tick, and render call.
      <br><br>
      <b>Built for speed & clarity:</b>
      <ul>
        <li><b>Zero lifetime gymnastics</b> — no <code>'w</code>, <code>'s</code>, or <code>'a</code> annotations anywhere</li>
        <li><b>Zero hidden I/O</b> — clock, logging, audio, and custom systems are explicit typed effects</li>
        <li><b>~2 s parallel Blood builds</b> — 458–478 functions compile into ~800 KB native ELF binaries</li>
      </ul>
    </td>
  </tr>
</table>

---

## Visual Showcase

All four images below are rendered **live by BevyBlood's pure-Blood 3D/2D engine** (`640×360` software PBR + Z-buffer + Fresnel rim lighting + soft contact shadows + distance fog):

| 3D Showcase (`PBR + Fresnel Rim + Shadows + Particles`) | Built-in Live Inspector, Profiler & 3D Gizmos (`I`, `Z`) |
| :---: | :---: |
| ![BevyBlood 3D Showcase](docs/media/showcase_3d.png) | ![BevyBlood Inspector & Gizmos](docs/media/showcase_3d_inspector_gizmos.png) |
| *Checkered floor, pedestal, hero cube, golden torus, 3-level `Planet → Moon → Satellite` hierarchy, bouncing physics ball, dual point lights & fountain particles* | *Real per-stage microsecond profiler bars, distinct archetype count (`ARCH: 16`), algebraic effect counter (`FXOPS: 451`), indented scene tree & 3D gizmos* |

| Wireframe Mesh Overlay (`V`) | Breakout 2D (`Camera2d`, Sprites, State, Audio) |
| :---: | :---: |
| ![BevyBlood Wireframe Overlay](docs/media/showcase_3d_wireframe.png) | ![BevyBlood Breakout 2D](docs/media/breakout_2d.png) |
| *Instant triangle topology overlay directly over lit 3D geometry — no custom shader pipeline required* | *Classic arcade demo with layer-sorted sprites, `StateMachine`, double-buffered `Events`, deferred `Commands`, particles, `AudioEffect` & `--autoplay`* |

---

## Design Goals

- **Effect-Driven**: Replace global singletons and complex mock frameworks with Blood's typed `effect` / `deep handler` system. Run the exact same game code against `RealClock` + `SdlAudioHandler` live, or `VirtualClock` + `HeadlessAudioHandler` in deterministic CI tests.
- **Deterministic by Construction**: Fixed-timestep accumulator, seeded xorshift RNG, `VirtualClock`, and bit-packed input replay produce identical physics, scores, and screenshots on every run.
- **Batteries-Included Debugging**: A live ECS Scene Inspector, per-stage microsecond Profiler, 3D Debug Gizmos, Wireframe Overlay, and JSON Scene Exporter ship right inside the engine — zero external crates needed.
- **Data-Oriented & Simple**: Generational `Entity` handles, `u64` archetype bitmasks, columnar component storage, double-buffered `Events`, deferred `Commands`, and zero-lifetime Blood code.
- **Fast Compile Times**: Full parallel LLVM 18 codegen builds every example and test suite in ~2 seconds.
- **Portable**: A minimal ~350-line C shim (`platform/bevy_platform.c`) isolates SDL3 window/input/audio, `libm`, clock, and file I/O — 100% of engine logic lives in Blood.

---

## Why BevyBlood Beats Vanilla Bevy

| Capability | Vanilla Rust Bevy | **BevyBlood 0.2** |
| --- | --- | --- |
| **Side-effect isolation & mocking** | Plugins / globals / trait gymnastics | **Typed algebraic effects** (`TimeEffect`, `LogEffect`, `AudioEffect`, `CustomSystemEffect`) — swap handlers in one `with ... handle` block |
| **Deterministic replay** | External crates + manual discipline | **Built-in `bevy.replay.ReplayLog`**: bit-packed inputs + RNG seed + `VirtualClock` + file save/load |
| **Live ECS Inspector & Hierarchy Tree** | Requires `bevy_egui` + `bevy-inspector-egui` | **Built-in overlay** (`I` / `--inspector`) with live `Parent → Child` tree, archetype count & `effect_ops` |
| **Per-Stage Frame Profiler** | Requires `puffin` / `tracy` | **Built-in microsecond profiler** inside `Schedule.run_stage` with live colored bars |
| **3D Debug Gizmos** | Separate setup | **Built-in `GizmoBuffer`** (`Z` / `--gizmos`): RGB axes, AABBs, bounding spheres, orbit rings, velocity arrows |
| **Wireframe Overlay & Rim Light** | Custom render pipeline flags | **Built-in toggle** (`V` / `--wireframe`) + **Fresnel rim lighting** |
| **Scene Snapshot Export** | Reflect / RON boilerplate | **One-key JSON export** (`K` or `--dump-scene out.json`) |
| **Compile times** | Heavy proc-macro / trait monomorphization | **~2 s** parallel codegen (`458–478` functions → ~800 KB ELF) |
| **Lifetime annotations** | Ubiquitous `'w`, `'s`, `'a` | **None** |

> **Honest scope note:** Vanilla Bevy has a mature GPU (`wgpu`) PBR pipeline, ecosystem, and years of production battle-testing. BevyBlood currently ships a pure-Blood software 3D/2D rasterizer (great for portability across Wayland, X11, and headless CI) with a clean `bevy/ffi` boundary ready for an optional hardware OpenGL/Vulkan backend.

---

## Quick Code Taste

```blood
mod bevy;

deep handler ShowcaseSystems for bevy.schedule.CustomSystemEffect {
    return(x) { x }
    op run_system(id, world_ptr) {
        let w: &mut bevy.ecs.World = @unsafe { &mut *(world_ptr as *mut bevy.ecs.World) };
        if id == 1 { setup_scene(w); }
        if id == 2 { update_hud(w); }
        resume(())
    }
}

fn main() -> i32 {
    let mut app = bevy.app.App.new();
    app.add_plugins(bevy.plugins.Plugin.DefaultPlugins);
    app.world.window.set_title("BevyBlood 0.2 — My Game");

    app.add_system(bevy.schedule.stage_startup(), 0, 1);
    app.add_system(bevy.schedule.stage_update(), 95, 2);

    // Swap RealClock <-> VirtualClock without changing a single line of game logic!
    with bevy.effects.RealClock {} handle {
        with bevy.effects.ConsoleLogger { count: 0 } handle {
            with ShowcaseSystems {} handle {
                app.run();
            };
        };
    };
    0
}
```

---

## Quick Start

**Requirements:** Linux x86-64, Blood `seed` + `libblood_runtime_blood.a` ([`jkindrix/blood`](https://github.com/jkindrix/blood)), LLVM 18 (`llc-18`), GCC, SDL3 (`pkg-config --libs sdl3`), Python 3.

```bash
# 1. Build showcase_3d, breakout_2d, and engine_tests
./build.sh all

# 2. Run the 48-assertion unit & integration test suite
./build.sh tests

# 3. Launch the interactive 3D showcase (SDL3 window on Wayland/X11)
./build/bin/showcase_3d

# 4. Launch Breakout 2D
./build/bin/breakout_2d
```

### Controls (`showcase_3d`)

| Key | Action |
| --- | --- |
| `WASD` / Arrows | Orbit camera & zoom |
| `Q` / `E` | Adjust camera pitch |
| `1` / `2` / `3` | Studio 3/4, Top-Down, Low Rim-Light camera presets |
| `I` | Toggle built-in **Inspector + Profiler** overlay |
| `Z` | Toggle **3D Debug Gizmos** (axes, AABBs, bounding sphere, velocity arrow, orbit ring) |
| `V` | Toggle **Wireframe** mesh overlay |
| `H` | Toggle soft contact shadows |
| `G` | Toggle 3D coordinate grid |
| `L` | Toggle lighting |
| `K` | Export live ECS scene snapshot to `scene_snapshot.json` |
| `Space` | Launch the bouncing physics ball |
| `P` / `R` / `Esc` | Pause / Reset camera / Quit |

### Headless CI / Screenshot Flags

```bash
./build/bin/showcase_3d --headless --frames 90 --inspector --gizmos \
  --screenshot build/inspector.ppm --dump-scene build/scene.json

./build/bin/showcase_3d --headless --frames 90 --wireframe --gizmos \
  --screenshot build/wireframe.ppm

./build/bin/breakout_2d --headless --autoplay --frames 180 \
  --screenshot build/breakout.ppm
```

---

## Verified Telemetry (`scene_snapshot.json` @ Frame 90)

| Metric | Value |
| --- | --- |
| **Test suite** | `48 / 48` passing (`ALL BEVYBLOOD TESTS PASSED!`) |
| **Live entities** | `58` (`16` distinct ECS archetypes) |
| **Tracked algebraic effect ops** | `451` |
| **Triangles drawn / draw calls** | `1,108` / `13` |
| **Per-stage CPU timings** | `First: 3 µs` · `FixedUpdate: 28 µs` · `Update: 62 µs` · `PostUpdate: 62 µs` · `Render (640×360 CPU PBR+rim+fog): 49.1 ms` · `Last: 9 µs` |

---

## Architecture

```
bevy-blood/
├── build.sh                     # Build driver (auto-detects llc-18 & normalizes Blood f32 IR constants)
├── platform/bevy_platform.c     # Thin C/SDL3/libm/file/clock shim (no engine logic)
├── bevy/
│   ├── ffi/mod.blood            # bridge "C" BevyPlatform bindings
│   ├── math/mod.blood           # Vec2, Vec3, Vec4, Quat, Mat4, Color, Rect, Aabb2d/3d, BoundingSphere, Ray3d
│   ├── effects/mod.blood        # LogEffect, TimeEffect, AudioEffect + real/headless handlers
│   ├── log/mod.blood            # Structured logging over LogEffect
│   ├── time/mod.blood           # Time resource (delta, fixed_delta, accumulator, pause, FPS)
│   ├── input/mod.blood          # ButtonInput + bitmask packing for Replay
│   ├── window/mod.blood         # WindowConfig & ClearColor (solid / sky gradient + fog)
│   ├── state/mod.blood          # StateMachine (OnEnter / OnExit / deferred transitions)
│   ├── diagnostics/mod.blood    # Diagnostics + per-stage profiler + effect_ops + archetype_count
│   ├── asset/mod.blood          # Generational Handle, Material, procedural Mesh primitives, Assets
│   ├── ecs/mod.blood            # Generational Entity, u64 archetypes, QueryFilter, Events, Commands, World
│   ├── hierarchy/mod.blood      # Parent → GlobalTransform Mat4 tree propagation
│   ├── physics/mod.blood        # FixedUpdate gravity, bounce restitution, sphere collisions, raycast, particles
│   ├── render/mod.blood         # 3D PBR-lite + Fresnel rim + checker + shadows + fog + wireframe + 2D + UI + 5x7 font
│   ├── gizmos/mod.blood         # Immediate-mode 3D debug gizmos
│   ├── replay/mod.blood         # Deterministic ReplayLog record/playback/serialization
│   ├── scene/mod.blood          # Zero-config JSON scene exporter & archetype analyzer
│   ├── inspector/mod.blood      # Built-in live Inspector & Profiler overlay
│   ├── audio/mod.blood          # Procedural tones over AudioEffect
│   ├── schedule/mod.blood       # Ordered stages + microsecond timing + CustomSystemEffect dispatch
│   ├── plugins/mod.blood        # MinimalPlugins, DefaultPlugins & subsystem plugins
│   └── app/mod.blood            # App builder & interactive SDL3 / headless loop
├── examples/
│   ├── showcase_3d.blood        # Flagship 3D PBR showcase
│   └── breakout_2d.blood        # Classic Breakout 2D arcade game
├── tests/
│   └── engine_tests.blood       # 48 unit & integration assertions
└── docs/media/                  # Hero banner, mascot, and rendered screenshots
```

---

## Roadmap

- [ ] Optional hardware **OpenGL 3.3 / Vulkan** backend behind `bevy/ffi`
- [ ] **Textured glTF / OBJ mesh & PNG texture** asset loader
- [ ] **Hot-reload** of scenes & replay files directly inside the Inspector
- [ ] **Interactive entity selection & Transform sliders** inside the Inspector overlay
- [ ] **Spatial audio panning** and multi-voice mixer via `AudioEffect`
- [ ] **Work-stealing parallel schedule** exploiting Blood's effect-checked pure systems

---

## Blood Compiler Notes (`seed` commit `363a8e14`)

- `build.sh` runs `seed` from the repo root with relative paths (works around non-ASCII UTF-8 handling in `mod` resolution).
- `build.sh` rounds `float 0x...` hex literals in emitted LLVM IR to exact IEEE-754 single-precision values before calling `llc-18`.
- Cross-module structs use `Type.new(...)` factory methods to avoid cross-module struct literal bugs in `seed`.
- `spawn` is a reserved keyword in Blood, so entity creation uses `world.spawn_entity()`.

---

## Contributing & License

Contributions are welcome — see [`CONTRIBUTING.md`](CONTRIBUTING.md).

Dual-licensed under either:
- **MIT License** ([`LICENSE-MIT`](LICENSE-MIT))
- **Apache License, Version 2.0** ([`LICENSE-APACHE`](LICENSE-APACHE))

at your option, matching both **Bevy** and **Blood**.

<p align="center">
  <sub>Built with 🩸 Blood · Inspired by Bevy Engine · Mascot & banner generated for BevyBlood</sub>
</p>
