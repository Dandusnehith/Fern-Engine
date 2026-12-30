# Fernhollow Project Status

**Last Updated:** 2026-12-29  
**Current Phase:** Phase 1 — Buildable Foundation (In Progress)  
**Overall Progress:** ~25%

---

## Phase Status

| Phase | Name | Status | Notes |
|-------|------|--------|-------|
| 0 | Workspace & Environment Audit | ✅ Complete | Tools detected, docs created |
| 1 | Buildable Foundation | 🔄 In Progress | CMake configured, compilation issues being resolved |
| 2 | Camera, Renderer, First Scene | ⏳ Pending | |
| 3 | Player & Interaction | ⏳ Pending | |
| 4 | First Region | ⏳ Pending | |
| 5 | Core Gameplay Loop | ⏳ Pending | |
| 6 | World & Characters | ⏳ Pending | |
| 7 | UI, Audio, Polish | ⏳ Pending | |
| 8 | Modding Tools | ⏳ Pending | |
| 9 | Release Candidate | ⏳ Pending | |

---

## Environment Audit Results

**Workspace:** `C:\Dev\Fernhollow` (empty, ready for new project)

**Toolchain:**
- ✅ CMake 4.4.4
- ✅ Ninja 1.13.2 (at `C:\Users\dandu\AppData\Local\Microsoft\WinGet\Packages\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe\ninja.exe`)
- ✅ Visual Studio 2022 BuildTools with MSVC 14.44.35207
- ✅ Windows SDK 10.0.26100.0
- ✅ Git 2.56.1
- ✅ .NET SDK 10.0.404 (and 11.0.101)
- ✅ Disk space: ~114 GB free on C:

**GPU:**
- ✅ NVIDIA GeForce RTX 5070 Laptop GPU (4 GB VRAM, driver 32.0.16.2140)
- ✅ Intel Arc 140T GPU (2 GB VRAM)

---

## Completed Items

- [x] Workspace inspected (empty)
- [x] Toolchain detected and verified
- [x] PROJECT_STATUS.md created
- [x] DECISIONS.md created with technical decisions
- [x] Repository directory structure created per specification
- [x] CMakeLists.txt with FetchContent for dependencies (SDL3, GLAD, GLM, nlohmann/json, cgltf, stb, miniaudio)
- [x] CMakePresets.json for Ninja and VS2022 generators
- [x] Build scripts (configure.ps1, build.ps1, run.ps1, test.ps1, package.ps1)
- [x] Core engine headers: core, config, timing, window, input, renderer, camera, shader, texture, mesh, sprite, audio, resource_manager, model_loader, entity, transform, scene, collision, ui
- [x] Game source structure with placeholder implementations
- [x] Build scripts (configure.cmd, build.cmd) for Developer Command Prompt
- [x] MSVC environment setup script (setup_msvc_env.ps1)
- [x] Documentation: README.md, LICENSE, .gitignore, .editorconfig

---

## In-Progress Items

- [ ] Fix remaining compilation errors:
  - [ ] Custom Result<void> type conversion issues
  - [ ] std::unexpected not available in C++20 (need custom implementation)
  - [ ] SDL3 API differences from SDL2 (gamepad, text input, cursor)
  - [ ] Miniaudio warning treated as error (shadow variable)
  - [ ] Config class template Get() with string literals
  - [ ] SDL_GL_GetProcAddress vs SDL_GL_GetProcAddress
  - [ ] String literal template deduction in Config::Get()
- [ ] Complete Phase 1 build

---

## Next Actions

1. Fix the custom Result type to properly handle void and type conversions
2. Replace std::unexpected with custom implementation
3. Fix SDL3 API calls for gamepad, text input, cursor
4. Disable miniaudio warning-as-error or fix the shadow variable
5. Fix Config::Get() template to handle string literals
6. Fix SDL_GL_GetProcAddress call
7. Get clean build for fern_engine and Fernhollow executable

---

## Known Issues / Decisions

See [DECISIONS.md](DECISIONS.md) for technical decisions.

**Key Decisions Made:**
- CMake with Ninja generator for fast builds
- C++20 with MSVC 14.44
- OpenGL 3.3 Core via GLAD
- SDL3 for windowing/input
- GLM for math
- nlohmann/json for serialization
- stb_image for image loading
- cgltf for glTF loading
- miniaudio for audio
- Custom Result type for C++20 compatibility (std::expected is C++23)
- SDL3 for windowing/input (API differs from SDL2)