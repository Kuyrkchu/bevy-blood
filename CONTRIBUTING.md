# Contributing to BevyBlood

Thank you for your interest in **BevyBlood**! Contributions—bug reports, engine subsystems, Blood compiler workarounds, demos, and documentation improvements—are very welcome.

## Development Workflow

1. Fork the repository and create a branch from `main`.
2. Make focused changes inside the appropriate module under `bevy/<subsystem>/mod.blood`.
3. Follow the project's Blood compiler conventions (`jkindrix/blood` `seed`):
   - Always construct cross-module structs via factory methods (`Type.new(...)`).
   - Avoid putting `fn(...)` pointers inside `Vec<T>` — dispatch user systems via `CustomSystemEffect`.
   - Use root-qualified paths (`bevy.math.Vec3`, `bevy.ecs.World`) across modules.
   - Keep `platform/bevy_platform.c` strictly limited to thin OS/SDL3/libm/file I/O boundaries.
4. Build and verify:
   ```bash
   ./build.sh all
   ./build.sh tests
   ./build/bin/showcase_3d --headless --frames 90 --inspector --gizmos --dump-scene build/scene.json
   ```
5. Open a pull request describing what changed and how you verified it.

## License

Unless you explicitly state otherwise, any contribution intentionally submitted for inclusion in BevyBlood is dual-licensed under **MIT** (`LICENSE-MIT`) or **Apache-2.0** (`LICENSE-APACHE`), matching Bevy and Blood.
