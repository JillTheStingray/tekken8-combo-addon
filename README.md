# Tekken 8 Combo Addon

A **ReShade addon** that renders an in-game combo overlay for Tekken 8 — no alt-tabbing, no separate window. The combo browser lives inside the game's DirectX 12 render pipeline, powered by ImGui via the ReShade Addon API.

Press **F10** in-game to toggle the overlay.

> ⚠️ **Offline / practice mode only.** Do not use in ranked online matches. ReShade is safe and widely used in the Tekken 8 community, but always use responsibly.

---

## Features

- 🎮 All 40 characters
- 🖼️ Proper button notation images (using textures extracted from the game's own pak files)
- 🏷️ Tag filters — Heat, Wall, Rage, CH
- 🔍 Search combos by notation or notes
- 💾 Reads the same `combo-cache.json` as the [Electron overlay app](https://github.com/JillTheStingray/tekken8-combo-overlay) — install both and they share data automatically
- 🔄 Built-in WinHTTP scraper as fallback if no cache exists

---

## Requirements

- Tekken 8 (PC / Steam)
- [ReShade 5.9.x](https://reshade.me/) installed for Tekken 8 (DirectX 12, **with addon support**)
- Visual Studio 2022 + CMake 3.25+ (to build from source)

---

## Quick Start

### 1 — Get the button textures (one-time setup)

The PNG images for each input token must come from somewhere. Two options:

**Option A — Extract from the game (best quality):**
1. Download [FModel](https://fmodel.app/)
2. Open your Tekken 8 install directory in FModel
3. Enter the AES key for Tekken 8 paks (search the modding community for the current key — it changes with updates)
4. Navigate to `Polaris/Content/UI/Common/Input/`
5. Export all textures as PNG
6. Rename files to match the slug names below and copy to `assets/input/`

**Option B — Download from the combo site:**

Run this PowerShell snippet to auto-download all icons from the combo website:
```powershell
$slugs = "n","f","b","u","d","df","db","uf","ub","fh","bh","uh","dh","dfh","dbh","ufh","ubh",
         "1","2","3","4","12","13","14","23","24","34","123","124","134","234","1234",
         "jf","hold","holdmax","tilde","delay","switch","bracket_op","bracket_cl","fe","dp","follow"
$base = "https://tekken8combo.kagewebsite.com/tpl/img/input"
$out  = "assets/input"
New-Item -ItemType Directory -Force -Path $out | Out-Null
foreach ($s in $slugs) {
    Invoke-WebRequest -Uri "$base/$s.svg" -OutFile "$out/$s.svg" -ErrorAction SilentlyContinue
    # Then convert SVG → PNG with Inkscape or cairosvg
}
```

> The addon expects **PNG files** at 64×64 or larger. SVG files need to be converted first.

### 2 — Build

```powershell
# Clone and pull vendor deps
git clone https://github.com/JillTheStingray/tekken8-combo-addon
cd tekken8-combo-addon

# ReShade headers (must match your installed ReShade version)
git clone --depth 1 --branch v5.9.2 https://github.com/crosire/reshade _reshade_src
xcopy /E /I _reshade_src\include vendor\reshade

# ImGui
git clone --depth 1 --branch v1.90.6 https://github.com/ocornut/imgui vendor\imgui

# Single headers
curl -L "https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp" -o vendor/nlohmann/json.hpp
curl -L "https://raw.githubusercontent.com/nothings/stb/master/stb_image.h"   -o vendor/stb/stb_image.h

# Configure + build
cmake --preset release-x64
cmake --build build/release-x64 --config RelWithDebInfo
```

Output: `build/release-x64/RelWithDebInfo/tekken8-combo-addon.addon64`

### 3 — Install

```powershell
.\scripts\install.ps1
# Or with a custom Tekken path:
.\scripts\install.ps1 -TekkenDir "D:\Games\TEKKEN 8"
```

### 4 — Play

Launch Tekken 8. In the ReShade overlay (Home key), check the **Add-ons** tab — `Tekken 8 Combo Overlay` should appear and be enabled.

Press **F10** in training mode to open the combo browser.

---

## Token slug reference

| Slug | Input | Slug | Input |
|------|-------|------|-------|
| `1`–`4` | buttons 1–4 | `12`,`13`… | button combos |
| `f`,`b`,`u`,`d` | directions | `df`,`db`,`uf`,`ub` | diagonals |
| `fh`,`bh`,`uh`,`dh` | hold directions | `dfh`… | hold diagonals |
| `fe` | Heat Dash (F) | `jf` | just-frame |
| `hold` | * hold | `holdmax` | *(max) |
| `tilde` | ~ slide | `delay` | < delay |
| `bracket_op` | ( | `bracket_cl` | ) |
| `switch` | (Switch) | `dp` | DP motion |
| `n` | neutral | `follow` | ► separator |

---

## Shared data with the Electron app

Both this addon and the [Electron overlay](https://github.com/JillTheStingray/tekken8-combo-overlay) read and write the same file:

```
%APPDATA%\Tekken 8 Combo Overlay\combo-cache.json
```

Install the Electron app first to pre-populate the cache — then the addon loads instantly without any network requests.

---

## Tech stack

| | |
|---|---|
| Language | C++17 |
| Build | CMake + MSVC (VS2022) |
| Rendering | ReShade Addon API + Dear ImGui |
| GPU | DirectX 12 (via ReShade resource API) |
| Data | nlohmann/json |
| Textures | stb_image |
| HTTP fallback | WinHTTP |

---

Built with [Claude Code](https://claude.ai/claude-code) 🤖
