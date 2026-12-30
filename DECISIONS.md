# Fernhollow Technical Decisions

**Last Updated:** 2026-12-29

---

## Decision Log

### 2026-12-29: Build System and Toolchain

**Decision:** Use CMake with Ninja generator (fallback to Visual Studio generator if Ninja PATH issues persist) for the build system.

**Alternatives Considered:**
- Pure Visual Studio solution (.sln) — less portable, harder to script
- Meson — less familiar, fewer C++ ecosystem integrations
- Premake — less standard for C++ projects

**Reasoning:** CMake is the industry standard for C++ projects, works well with vcpkg/Conan for dependencies, and integrates with all major IDEs. Ninja provides faster incremental builds.

**Implementation:** CMake 4.4.4 with Ninja 1.13.2. Ninja installed via winget at non-standard location; will use full path or VS generator as fallback.

---

### 2026-12-29: C++ Standard and Compiler

**Decision:** C++20 with MSVC 14.44 (VS 2022 BuildTools).

**Alternatives Considered:**
- C++17 — fewer modern features, more verbose
- C++23 — not fully supported by MSVC yet
- Clang/LLVM on Windows — possible but MSVC is native and well-supported

**Reasoning:** C++20 provides modules, concepts, ranges, coroutines, and `std::format` which simplify engine code. MSVC has excellent C++20 support and is the native Windows compiler.

---

### 2026-12-29: Graphics API

**Decision:** OpenGL 3.3 Core Profile via GLAD loader.

**Alternatives Considered:**
- Vulkan — excessive complexity for a 2.5D cozy game
- DirectX 11/12 — Windows-only, more verbose
- Higher OpenGL version (4.x) — 3.3 Core has all needed features for 2.5D rendering

**Reasoning:** OpenGL 3.3 Core is widely supported, has all features needed for 2D/2.5D rendering (shaders, VBOs, VAOs, FBOs, instancing), and keeps the renderer simple. GLAD provides a minimal, single-header loader.

---

### 2026-12-29: Windowing and Input

**Decision:** SDL3 for window management, input, and platform abstraction.

**Alternatives Considered:**
- GLFW — lighter but less feature-complete (no audio, no gamepad abstraction)
- Raw Win32 — maximum control but high maintenance burden
- Qt — too heavy, licensing concerns

**Reasoning:** SDL3 provides window management, input (keyboard, mouse, gamepad), audio subsystem, and cross-platform support in one well-maintained library. Version 3 is the current stable release.

---

### 2026-12-29: Math Library

**Decision:** GLM (OpenGL Mathematics) for linear algebra.

**Alternatives Considered:**
- DirectXMath — Windows-only, row-major conventions
- Eigen — heavier, more linear-algebra focused than graphics
- Custom math — reinventing the wheel

**Reasoning:** GLM is header-only, matches GLSL conventions, widely used with OpenGL, and has all needed types (vec2/3/4, mat4, quat) and functions.

---

### 2026-12-29: JSON Serialization

**Decision:** nlohmann/json (single-header version).

**Alternatives Considered:**
- RapidJSON — faster but more verbose API
- simdjson — very fast but requires C++20 SIMD, more complex integration
- Custom binary format — premature optimization

**Reasoning:** nlohmann/json has an excellent C++ API, single-header deployment, good performance for game data sizes, and is the de facto standard for C++ JSON.

---

### 2026-12-29: Image Loading

**Decision:** stb_image.h (single-header).

**Alternatives Considered:**
- stb_image + stb_image_write — included in stb_image
- FreeImage — heavier dependency
- DirectXTex — Windows-only

**Reasoning:** stb_image is public domain, single-header, supports PNG/JPG/BMP/TGA/PSD/GIF/HDR/PIC, and is trivial to integrate.

---

### 2026-12-29: 3D Model Loading

**Decision:** cgltf (single-file C library) for glTF 2.0 loading.

**Alternatives Considered:**
- tinygltf — C++, header-only, heavier
- Assimp — large, many dependencies, overkill
- Custom glTF parser — reinventing the wheel

**Reasoning:** cgltf is a single .c/.h pair, no dependencies, fast, supports glTF 2.0 fully, and is used in production engines. Fits the "small, maintained" requirement.

---

### 2026-12-29: Audio

**Decision:** miniaudio (single-file C library).

**Alternatives Considered:**
- SDL3_audio — limited features, no positional audio
- OpenAL — separate dependency, more complex
- FMOD/Wwise — proprietary, licensing costs
- SoLoud — C++, larger

**Reasoning:** miniaudio is single-file, supports playback, mixing, positional audio, multiple backends (WASAPI, DirectSound, WinMM), and has a permissive license (MIT/zlib).

---

### 2026-12-29: Modding Language

**Decision:** C# 14 / .NET 10 for managed mods, with Roslyn for runtime compilation.

**Alternatives Considered:**
- Lua — lighter but less powerful for complex mods
- C++ plugins — unsafe, no sandbox, hard to distribute
- WebAssembly — complex integration, limited ecosystem
- Python — heavy runtime, GIL issues

**Reasoning:** C#/.NET provides a rich ecosystem, good performance, Roslyn enables runtime compilation and diagnostics, and .NET 10 is the specified target. The in-process model is documented as not a security sandbox.

---

### 2026-12-29: Coordinate System

**Decision:** Right-handed, Y-up, meters as world units. Camera: orthographic projection with 3/4 view (isometric-inspired).

**Details:**
- World: X = east, Y = up, Z = north (right-handed, Y-up)
- Units: 1.0 = 1 meter
- Camera: Orthographic, positioned at ~45° elevation, ~45° azimuth (classic 3/4 view)
- Sprite plane: XZ plane (billboards face camera on Y axis)
- Ground contact: Y = 0 is ground level

**Reasoning:** Y-up matches glTF and most 3D tools. Meters are intuitive. Orthographic 3/4 view gives the cozy 2.5D look without perspective distortion.

---

### 2026-12-29: Entity/Component Model

**Decision:** Lightweight component-based system (not full ECS). Entities = uint64 IDs, Components = plain structs stored in `std::vector` per component type, Systems = functions operating on component arrays.

**Alternatives Considered:**
- Full ECS (EnTT, flecs) — adds complexity, overkill for scope
- Deep inheritance hierarchy — rigid, hard to extend
- Pure data-oriented with archetypes — complex to implement correctly

**Reasoning:** A simple component-array approach gives cache-friendly iteration, clear ownership, easy serialization, and is trivial to debug. The game scope doesn't need archetype-based ECS complexity.

---

### 2026-12-29: Fixed Timestep Simulation

**Decision:** Fixed timestep (1/60s) for simulation, variable timestep for rendering. Accumulator pattern with interpolation.

**Reasoning:** Deterministic simulation for gameplay systems (movement, physics, gardening growth), smooth rendering at any framerate, standard game loop pattern.

---

### 2026-12-29: Asset Management

**Decision:** Centralized `ResourceManager` with string IDs (e.g., "models/tree_01.gltf"), reference-counted handles, async loading for non-critical assets.

**Reasoning:** Stable IDs enable data-driven content, reference counting prevents premature unload, async loading keeps frame times smooth.

---

### 2026-12-29: Save Format

**Decision:** JSON with versioned schema. Atomic writes via temp file + rename. Backup copy kept.

**Reasoning:** Human-readable for debugging, nlohmann/json handles it natively, versioning enables migrations, atomic writes prevent corruption.

---

### 2026-12-29: Testing Framework

**Decision:** CTest (built into CMake) with custom test executable linking game code.

**Alternatives Considered:**
- GoogleTest — extra dependency
- Catch2 — single-header but extra complexity
- Custom — no standard reporting

**Reasoning:** CTest integrates with CMake, no extra dependencies, works with CI/CD, sufficient for unit and integration tests.

---

### 2026-12-29: Build System and Compilation Fixes

**Decision:** Use custom Result type instead of std::expected (C++23), implement custom unexpected replacement.

**Alternatives Considered:**
- Upgrade to C++23 — not fully supported by MSVC yet
- Use boost::outcome — extra dependency
- Use tl::expected — extra dependency, single-header but still external

**Reasoning:** Custom Result type gives full control, no external dependencies, works with C++20. The void specialization and type conversion needed careful implementation.

---

### 2026-12-29: SDL3 API Adaptation

**Decision:** Simplify gamepad support initially, use correct SDL3 API for text input and cursor.

**Alternatives Considered:**
- Use SDL2 — older, but stable API
- Wait for SDL3 to stabilize — timeline uncertain
- Implement full gamepad with current SDL3 API — API unstable, functions missing

**Reasoning:** SDL3 is the future but API is still evolving. Simplify gamepad for now, implement properly when API stabilizes. Use correct SDL3 functions for text input (SDL_StartTextInput/SDL_StopTextInput with window pointer) and cursor (SDL_ShowCursor/SDL_HideCursor).

---

### 2026-12-29: Miniaudio Warning Handling

**Decision:** Disable warning-as-error for miniaudio subproject or patch the shadow variable.

**Reasoning:** The miniaudio single-header library has a shadow variable warning that triggers /WX. Since it's a third-party library, we shouldn't modify it. Options: disable /WX for miniaudio target, or patch the warning in the build.