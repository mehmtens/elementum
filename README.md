# ⚡ Elementum — High-Performance Pixel Physics Engine & Sandbox

[![Live Demo](https://img.shields.io/badge/Live_Demo-Play_in_Browser-brightgreen?style=for-the-badge&logo=googlechrome)](https://mehmtens.github.io/elementum/)
[![C++](https://img.shields.io/badge/Language-C%2B%2B17-blue?style=for-the-badge&logo=c%2B%2B)](https://isocpp.org/)
[![WebAssembly](https://img.shields.io/badge/Platform-WebAssembly-654FF0?style=for-the-badge&logo=webassembly)](https://webassembly.org/)
[![Raylib](https://img.shields.io/badge/Library-Raylib_5.0-red?style=for-the-badge)](https://www.raylib.com/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge)](LICENSE)

An interactive, 60 FPS cellular automata 2D pixel physics sandbox built in **C++** and compiled to **WebAssembly (WASM)**. Features realistic material dynamics, chemical reactions, thermodynamics, explosive chain reactions, and a custom spatial **Dirty Chunking** optimization engine.

👉 **[🎮 Play the Live WebAssembly Demo Directly in Your Browser!](https://mehmtens.github.io/elementum/)**

---

## 🔬 Features & Chemical Interactions

Elementum simulates thousands of individual particles with unique physical properties (gravity, density, viscosity, state changes, flammability):

* 🏖️ **Sand (`SAND`):** Stacks naturally according to friction and angle of repose. Sinks in liquids.
* 💧 **Water (`WATER`):** Liquid dispersion and leveling physics. Extinguishes fire.
* 🌋 **Lava (`LAVA`):** Highly viscous molten rock. Ignites wood and gunpowder; turns into solid **Stone** upon touching water while converting water into rising **Steam**.
* 🧪 **Acid (`ACID`):** Corrosive liquid that dissolves most organic and mineral matter, generating smoke byproduct.
* 🔥 **Fire (`FIRE`) & 💨 Smoke (`SMOKE`):** Buoyancy-driven particle dispersion. Ignites flammable matter with life decay.
* 🌲 **Wood (`WOOD`):** Solid flammable material that chars, burns, and slowly decomposes into ash/fire.
* 💣 **Gunpowder (`GUNPOWDER`):** Highly volatile particulate that undergoes rapid thermal chain reactions (explosions) when sparked by fire or lava.
* 🛢️ **Powder Barrels (`B` Key):** Destructible pre-assembled structures packed with gunpowder.

---

## ⚙️ Architecture & Technical Highlights

### 1. Spatial Partitioning & Dirty Chunking Optimization
* The $320 \times 240$ simulation grid (76,800 cells) is divided into **$16 \times 16$ pixel chunks** ($20 \times 15 = 300$ total chunks).
* Chunks with no moving particles automatically enter a **sleep state**, bypassing redundant CPU processing cycles.
* Particles moving near boundaries dynamically wake adjacent chunks, **reducing idle CPU overhead by up to 85%**.
* Toggle the visual chunk debugger in real-time with **`F3`** (Active chunks: 🔴 Red, Sleeping chunks: ⚪ Gray).

### 2. High Cache Locality (Flat 1D Buffer)
* Utilizes a contiguous 1D array (`grid[y * GRID_WIDTH + x]`) instead of multi-dimensional pointers (`grid[y][x]`), maximizing CPU L1/L2 data cache hit rates.

### 3. Anti-Directional Bias & Double-Update Protection
* Employs bottom-to-top traversal with alternating horizontal scanlines ($X \rightarrow$ and $\leftarrow X$) to eliminate gravitational and directional bias.
* Frame-stamped boolean flags prevent particles from updating multiple times in a single tick.

### 4. Zero-Install WebAssembly Pipeline
* Built with `Emscripten (em++)` targeting WebGL (OpenGL ES 2.0) with zero external runtime dependencies.

---

## 🎮 Controls & Keybindings

| Key / Input | Action |
| :--- | :--- |
| **Left Click + Drag** | Place selected element |
| **Right Click + Drag** | Erase particles (Empty) |
| **`1` - `8`** | Select element (1: Sand, 2: Water, 3: Stone, 4: Acid, 5: Fire, 6: Wood, 7: Gunpowder, 8: Lava) |
| **`B`** | Spawn a Powder Barrel at cursor position |
| **`F3`** | Toggle **Dirty Chunking Debug Grid** |
| **`R`** | Reset to interactive Demo Scene |
| **`C`** | Clear entire canvas |

---

## 🛠️ Local Build Instructions

### Prerequisites
* [Emscripten SDK (emsdk)](https://emscripten.org/docs/getting_started/downloads.html)
* C++17 compatible compiler

### Building for Web (WebAssembly)
```bash
# 1. Compile Raylib Web Archive (if not already built)
cd raylib-web/src
emcc -c rcore.c rshapes.c rtextures.c rtext.c rmodels.c -DPLATFORM_WEB -DGRAPHICS_API_OPENGL_ES2 -Os
emar rcs libraylib.a rcore.o rshapes.o rtextures.o rtext.o rmodels.o
cd ../..

# 2. Compile Elementum
em++ -o index.html main.cpp -Os -Wall -DPLATFORM_WEB -DGRAPHICS_API_OPENGL_ES2 -Iraylib-web/src -Lraylib-web/src -lraylib -s USE_GLFW=3 -s ALLOW_MEMORY_GROWTH=1

# 3. Run local server
emrun --no_browser_cache index.html
