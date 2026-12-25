# BevyBlood 🩸

**An effect-driven, Bevy-inspired 2D & 3D game engine written in [Blood](https://github.com/jkindrix/blood) (LLVM 18)** — engineered to fix the biggest ergonomic and debugging pain points of vanilla Rust Bevy using Blood's typed **algebraic effects**.

*Клон и развитие архитектуры **Bevy Engine** на языке **Blood** с алгебраическими эффектами, встроенным инспектором/профайлером, гизмо, детерминированным реплеем, экспортом сцены в JSON, Fresnel rim-lighting и wireframe-режимом.*

---

## Screenshots

| 3D Showcase (PBR + Fresnel Rim + Shadows + Particles) | Built-in Inspector, Profiler & 3D Gizmos (`I`, `Z`) |
| --- | --- |
| ![BevyBlood 3D Showcase](docs/media/showcase_3d.png) | ![BevyBlood Inspector & Gizmos](docs/media/showcase_3d_inspector_gizmos.png) |

| Wireframe Mesh Overlay (`V`) | Breakout 2D (`Camera2d`, Sprites, State, Audio) |
| --- | --- |
| ![BevyBlood Wireframe Overlay](docs/media/showcase_3d_wireframe.png) | ![BevyBlood Breakout 2D](docs/media/breakout_2d.png) |

---

## Why BevyBlood Improves on Vanilla Bevy Engine

| Capability | Vanilla Rust Bevy | **BevyBlood 0.2** |
| --- | --- | --- |
| **Hidden side effects & mocking** | Plugins / globals / trait gymnastics | **Typed algebraic effects** (`TimeEffect`, `LogEffect`, `AudioEffect`, `CustomSystemEffect`) — swap live vs headless/deterministic handlers with one `with ... handle` block |
| **Deterministic replay** | Requires external crates & manual discipline | **Built-in `bevy.replay.ReplayLog`**: bit-packed input stream + deterministic RNG + `VirtualClock` (`save_to_file` / `load_from_file`) |
| **Live ECS Inspector & Hierarchy Tree** | Requires `bevy_egui` + `bevy-inspector-egui` | **Built-in zero-config overlay** (`I` / `--inspector`): live named `Parent → Child → Grandchild` tree, distinct archetype count, and effect-op counter |
| **Per-Stage Frame Profiler** | Requires `puffin` / `tracy` integration | **Built-in microsecond profiler** inside `Schedule.run_stage` with live colored bars (`FIRST`, `PRE`, `STATE`, `FIXED`, `UPDT`, `POST`, `RENDR`, `LAST`) |
| **3D Debug Gizmos** | Separate feature/setup | **Built-in `bevy.gizmos.GizmoBuffer`** (`Z` / `--gizmos`): RGB local axes, orbit rings, AABBs, bounding-sphere wireframes, velocity arrows |
| **Wireframe Overlay & Rim Light** | Requires custom pipeline/shader flags | **Built-in live toggle** (`V` / `--wireframe`) + **Fresnel rim lighting** in the material shader |
| **Scene Snapshot Export** | Boilerplate reflect/ron setup | **One-key JSON export** (`K` or `--dump-scene out.json`) with entities, generations, names, parents, transforms, velocities, archetypes & profiler timings |
| **Compile speed** | Heavy generic/trait monomorphization | **~2 seconds** parallel Blood codegen (`458–478` functions → ~800 KB native ELF binaries!) |
| **Lifetime annotations** | Ubiquitous `'w`, `'s`, `'a` | **Zero lifetime annotations** (Blood's memory model) |

> **Honest note:** BevyBlood currently uses a pure-Blood software 3D/2D rasterizer blitted via a tiny SDL3 platform shim (`platform/bevy_platform.c`, ~350 lines with zero engine logic). It is intentionally designed for zero-dependency portability across Wayland, X11, and headless CI. A hardware OpenGL/Vulkan backend can be slotted behind the same `bevy/ffi` boundary next.

---

## Architecture

```
bevy-blood/
├── build.sh                     # Build script (auto-detects llc-18 / Blood LLVM 18 IR fixup)
├── platform/bevy_platform.c     # Thin C/SDL3/libm/file/clock shim (no engine logic)
├── bevy/
│   ├── ffi/mod.blood            # bridge "C" BevyPlatform bindings
│   ├── math/mod.blood           # Vec2, Vec3, Vec4, Quat, Mat4, Color, Rect, Aabb2d/3d, BoundingSphere, Ray3d
│   ├── effects/mod.blood        # LogEffect, TimeEffect, AudioEffect + real/headless handlers
│   ├── log/mod.blood            # Structured logging over LogEffect
│   ├── time/mod.blood           # Time resource (delta, fixed_delta, accumulator, pause, FPS)
│   ├── input/mod.blood          # ButtonInput (pressed, just_pressed, just_released) + bitmask packing
│   ├── window/mod.blood         # WindowConfig & ClearColor (solid / sky gradient + fog)
│   ├── state/mod.blood          # StateMachine (OnEnter / OnExit / deferred transitions)
│   ├── diagnostics/mod.blood    # Diagnostics + per-stage profiler + effect_ops + archetype_count
│   ├── asset/mod.blood          # Generational Handle, Material, Mesh (Cuboid/Plane/Sphere/Torus/Cylinder/Pyramid), Assets
│   ├── ecs/mod.blood            # Generational Entity, u64 bitmask archetypes, QueryFilter (With/Without/Changed/Added),
│   │                            # Double-buffered Events, Deferred Commands, columnar World
│   ├── hierarchy/mod.blood      # Parent -> GlobalTransform Mat4 tree propagation
│   ├── physics/mod.blood        # FixedUpdate gravity, restitution bounce, sphere collisions, raycast, particles
│   ├── render/mod.blood         # Framebuffer, 3D PBR-lite + Fresnel rim + checker + contact shadows + fog +
│   │                            # wireframe overlay + 2D sprites + particles + UI panels + 5x7 bitmap font
│   ├── gizmos/mod.blood         # Immediate-mode 3D debug gizmos (axes, AABB, sphere_wire, arrow, circle_xz)
│   ├── replay/mod.blood         # Deterministic ReplayLog record/playback/serialize/deserialize
│   ├── scene/mod.blood          # Zero-config ECS JSON snapshot exporter & archetype analyzer
│   ├── inspector/mod.blood      # Built-in live Inspector & per-stage Profiler overlay
│   ├── audio/mod.blood          # Procedural tones routed through AudioEffect
│   ├── schedule/mod.blood       # Ordered stages + microsecond timing + CustomSystemEffect dispatch
│   ├── plugins/mod.blood        # MinimalPlugins, DefaultPlugins & subsystem plugins
│   └── app/mod.blood            # App builder & interactive SDL3 / headless loop
├── examples/
│   ├── showcase_3d.blood        # Flagship 3D PBR showcase with hierarchy, lights, physics, particles, inspector & gizmos
│   └── breakout_2d.blood        # Breakout 2D arcade demo (Camera2d, sprites, states, events, commands, audio, --autoplay)
└── tests/
    └── engine_tests.blood       # 48 unit & integration assertions across all engine modules
```

---

## Build & Run

**Requirements:** Linux x86-64, Blood `seed` + `libblood_runtime_blood.a` (`jkindrix/blood`), LLVM 18 (`llc-18`), GCC, SDL3 (`pkg-config --libs sdl3`), Python 3.

```bash
# Build showcase_3d, breakout_2d, and engine_tests
./build.sh all

# Run the full 48-assertion engine test suite
./build.sh tests

# Run interactive 3D showcase (SDL3 window on Wayland/X11)
./build/bin/showcase_3d

# Run interactive Breakout 2D
./build/bin/breakout_2d
```

### Showcase 3D Controls & CLI Flags

| Key | Action |
| --- | --- |
| `WASD` / Arrows | Orbit camera & zoom |
| `Q` / `E` | Adjust camera pitch |
| `1` / `2` / `3` | Studio 3/4, Top-Down, Low Rim-Light camera presets |
| `I` | Toggle built-in **Inspector + Profiler** overlay |
| `Z` | Toggle **3D Debug Gizmos** (axes, AABBs, bounding spheres, velocity arrow, orbit ring) |
| `V` | Toggle **Wireframe** mesh overlay |
| `H` | Toggle soft contact shadows |
| `G` | Toggle 3D coordinate grid |
| `L` | Toggle lighting |
| `K` | Export live ECS scene snapshot to `scene_snapshot.json` |
| `Space` | Launch the bouncing physics ball |
| `P` / `R` / `Esc` | Pause / Reset camera / Quit |

Headless CLI flags:
```bash
./build/bin/showcase_3d --headless --frames 90 --inspector --gizmos --screenshot build/out.ppm --dump-scene build/scene.json
./build/bin/showcase_3d --headless --frames 90 --wireframe --gizmos --screenshot build/wire.ppm
./build/bin/breakout_2d --headless --autoplay --frames 180 --screenshot build/breakout.ppm
```

---

## Verified Benchmark & Telemetry (from `scene_snapshot.json` at Frame 90)

- **Tests:** `48 / 48` passing (`ALL BEVYBLOOD TESTS PASSED!`)
- **Entities:** `58` live (`16` distinct ECS archetypes)
- **Effect Ops:** `451` tracked algebraic effect invocations
- **Triangles Drawn:** `1,108` across `13` draw calls
- **Per-Stage CPU Timings:** `First: 3 µs`, `FixedUpdate (physics): 28 µs`, `Update: 62 µs`, `PostUpdate (hierarchy + gizmos + commands): 62 µs`, `Render (640×360 CPU PBR+rim+fog): 49.1 ms`, `Last: 9 µs`

## Blood Compiler Notes (`seed` commit `363a8e14`)

- `build.sh` runs `seed` from the project root using relative paths (works around non-ASCII UTF-8 handling in `mod` resolution).
- `build.sh` rounds `float 0x...` hex constants in emitted LLVM IR to exact IEEE-754 single-precision values before invoking `llc-18`.
- Cross-module structs are always constructed via `Struct.new(...)` factory methods to avoid cross-module literal initialization bugs in `seed`.
- `spawn` is a reserved keyword in Blood, so entity creation uses `world.spawn_entity()`.

## License

Dual-licensed under either **MIT** ([`LICENSE-MIT`](LICENSE-MIT)) or **Apache-2.0** ([`LICENSE-APACHE`](LICENSE-APACHE)), matching Bevy and Blood.
