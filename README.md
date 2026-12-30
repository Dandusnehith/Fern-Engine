# Fernhollow

*A cozy woodland exploration and life-simulation adventure*

![Fernhollow]([docs/images/banner.png](https://github.com/Dandusnehith/Fern-Engine/blob/main/blob/main/docs/images/banner.png))

## Overview

Fernhollow is a peaceful, cozy game set in a secluded woodland valley. You arrive as a newcomer and gradually help restore the village and surrounding natural areas to their former beauty. Explore forest trails, gather resources, tend a garden, craft useful objects, meet memorable residents, and uncover the valley's gentle mysteries.

**Status:** Early Development (Phase 0-1)  
**Platform:** Windows 11 x64  
**Language:** C++20 / C# 14 (.NET 10)  
**Engine:** Custom (SDL3 + OpenGL 3.3)

---

## Features (Planned)

- 🌲 **Exploration** - Connected woodland region with village, garden, woods, brookside, and landmarks
- 🌱 **Gardening** - Plant, water, and harvest crops with realistic growth cycles
- 🔨 **Crafting** - Data-driven recipe system for tools, furniture, and restoration materials
- 🏗️ **Restoration** - Repair landmarks and restore shared spaces with visible world changes
- 👥 **Characters** - Memorable NPCs with distinct personalities, schedules, and stories
- 📜 **Quests** - Main restoration arc and optional character requests
- 🌤️ **Time & Weather** - Day/night cycle, dynamic weather, seasonal architecture
- 🎮 **Modding** - C#/.NET modding API with example mod
- ♿ **Accessibility** - Remappable controls, volume sliders, text scaling, color-blind friendly

---

## Building

### Prerequisites

- **Windows 11** (x64)
- **Visual Studio 2022 BuildTools** with C++ workload
- **CMake 3.25+**
- **Ninja** (optional, for faster builds)
- **.NET SDK 10.0+** (for modding tools)
- **Git**

### Quick Start

```powershell
# Clone repository
git clone https://github.com/DS_DEX_DEV/Fernhollow.git
cd Fernhollow

# Configure (uses Ninja generator by default)
.\scripts\configure.ps1

# Build Release
.\scripts\build.ps1

# Run
.\scripts\run.ps1
```

### Build Presets

| Preset | Generator | Config | Use Case |
|--------|-----------|--------|----------|
| `windows-ninja` | Ninja | Release | Fast iterative builds |
| `windows-ninja-debug` | Ninja | Debug | Debugging with symbols |
| `windows-vs2022` | VS 2022 | Release | IDE development |

```powershell
# Debug build
.\scripts\configure.ps1 -Preset windows-ninja-debug
.\scripts\build.ps1 -Preset windows-ninja-debug -Config Debug

# Visual Studio solution
.\scripts\configure.ps1 -Preset windows-vs2022
# Open build/windows-vs2022/Fernhollow.sln
```

### Running Tests

```powershell
.\scripts\test.ps1
```

### Packaging

```powershell
.\scripts\package.ps1
# Creates dist/Fernhollow-Windows-x64.zip
```

---

## Project Structure

```
Fernhollow/
├── CMakeLists.txt          # Main CMake configuration
├── CMakePresets.json       # Build presets
├── PROJECT_STATUS.md       # Development status tracking
├── DECISIONS.md            # Technical decision log
├── scripts/                # Build automation
│   ├── configure.ps1
│   ├── build.ps1
│   ├── run.ps1
│   ├── test.ps1
│   └── package.ps1
├── engine/                 # Core engine (C++)
│   ├── include/fern/       # Public headers
│   └── src/                # Implementation
│       ├── core/           # Logging, config, timing
│       ├── platform/       # Window, input (SDL3)
│       ├── render/         # OpenGL 3.3 renderer
│       ├── audio/          # Audio (miniaudio)
│       ├── assets/         # Resource management
│       ├── scene/          # ECS, transforms, collision
│       └── ui/             # Immediate-mode UI
├── game/                   # Gameplay code (C++)
│   ├── src/                # Systems
│   │   ├── player/         # Player controller
│   │   ├── world/          # World, time, weather
│   │   ├── items/          # Item definitions
│   │   ├── inventory/      # Inventory system
│   │   ├── crafting/       # Recipe system
│   │   ├── gardening/      # Garden & plants
│   │   ├── npc/            # NPCs & AI
│   │   ├── dialogue/       # Dialogue system
│   │   ├── quests/         # Quest system
│   │   ├── save/           # Save/load
│   │   └── ui/             # Game UI
│   └── data/               # JSON game data
├── content/                # Game assets
│   ├── models/             # .glTF models
│   ├── textures/           # PNG textures
│   ├── sprites/            # 2D sprites
│   ├── audio/              # OGG/WAV audio
│   └── fonts/              # TTF fonts
├── modding/                # Modding platform (C#)
│   ├── api/                # Public mod API
│   ├── examples/           # Example mods
│   └── runtime/            # Mod loader
├── tools/                  # Development tools
│   ├── fernmod/            # Mod CLI tool
│   └── asset_validator/    # Asset validation
├── third_party/            # Vendored dependencies
└── docs/                   # Documentation
```

---

## Development Phases

| Phase | Name | Status |
|-------|------|--------|
| 0 | Workspace & Environment Audit | ✅ Complete |
| 1 | Buildable Foundation | 🔄 In Progress |
| 2 | Camera, Renderer, First Scene | ⏳ Pending |
| 3 | Player & Interaction | ⏳ Pending |
| 4 | First Region | ⏳ Pending |
| 5 | Core Gameplay Loop | ⏳ Pending |
| 6 | World & Characters | ⏳ Pending |
| 7 | UI, Audio, Polish | ⏳ Pending |
| 8 | Modding Tools | ⏳ Pending |
| 9 | Release Candidate | ⏳ Pending |

See [PROJECT_STATUS.md](PROJECT_STATUS.md) for detailed progress.

---

## Controls (Default)

| Key | Action |
|-----|--------|
| WASD / Arrow Keys | Move |
| E | Interact |
| I | Inventory |
| J | Journal |
| M | Map |
| Esc | Pause / Close |
| Left Shift | Run |
| 1-0 | Quickbar |
| Mouse | UI / Camera |

---

## Configuration

Settings are stored in `config/config.json` (created on first run):

```json
{
  "graphics": {
    "width": 1920,
    "height": 1080,
    "fullscreen": false,
    "vsync": true,
    "quality": "medium"
  },
  "audio": {
    "master_volume": 1.0,
    "music_volume": 0.8,
    "effects_volume": 1.0
  }
}
```

---

## Modding

Fernhollow supports C#/.NET mods via the `fernmod` CLI tool.

```powershell
# Create a new mod
fernmod create "MyMod"

# Build mod
fernmod build

# Package as .fmod
fernmod package
```

See [docs/MODDING.md](docs/MODDING.md) for full documentation.

---

## Third-Party Licenses

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for a complete list of third-party libraries and their licenses.

Key dependencies:
- **SDL3** - zlib license
- **GLAD** - MIT license
- **GLM** - MIT license
- **nlohmann/json** - MIT license
- **stb_image** - Public domain
- **cgltf** - MIT license
- **miniaudio** - MIT license

---

## Contributing

This is a personal project by **Dandusnehith** (DS_DEX_DEV Studios).  
Contributions are welcome via issues and pull requests.

---

## License

Fernhollow is proprietary. All rights reserved.  
See [LICENSE](LICENSE) for details.

---

*"The valley remembers those who care for it."*
