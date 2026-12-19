# Object-Oriented-Programming

Laboratory works, module control work (MKW), and course project (RGR) for the **Object-Oriented Programming** course (KPI, FIOT, Variant 15).
All assignments are implemented in **C++17** using the native **Win32 API** (GDI, Common Controls, IPC), progressing from modular dialog applications to an extensible vector graphics editor, a multi-process IPC system, and a software 3D graphics viewer.

## Overview

Each assignment is structured as a standalone **MinGW-w64 / GNU Make** project compiled with static linking and zero external UI frameworks. Labs 2–5 incrementally refactor a single 2D graphics editor through core OOP principles and design patterns, Lab 6 implements inter-process communication across three independent executables, and the RGR builds a five-layer software 3D rendering pipeline from scratch.

### Core Focus

1. **Modular Win32 Architecture** — separation of UI resources (`resource.rc`, `resource.h`), window procedures, and domain modules with acyclic `#include` hierarchies.
2. **Polymorphism & Inheritance** — `Shape` and `Mesh3D` hierarchies, virtual rendering, multiple inheritance (`CubeShape`, `LineOOShape`), and virtual base classes.
3. **Design Patterns** — Meyers' Singleton (`MyEditor`), Adapter (`ScreenAdapter`), and decoupled callback-based synchronization between modeless UI and editor state.
4. **Inter-Process Communication (IPC)** — `WM_COPYDATA`, `CF_UNICODETEXT` Clipboard transfer, custom `WM_APP` messages, and process lifecycle orchestration (`CreateProcessW`, `FindWindowW`).
5. **Software 2D/3D GDI Rendering** — double-buffered drawing (`CreateCompatibleDC` + `BitBlt`), 4×4 affine transformations, perspective/orthographic projections, back-face culling, Lambert flat shading, and Painter's algorithm.

## Labs & Results

| # | Topic | Key Artifacts & Focus | Directory | Score |
| :---: | :--- | :--- | :---: | :---: |
| 1 | Modular Dialog Applications | Isolated `module1` (`ListBox`) & `module2` (`Edit`), encapsulated dialog callbacks, [report](./Lab1/Lab1_IM-55_Матвіїв.Р.С.pdf) | [`Lab1/`](./Lab1/) | 6/6 |
| 2 | Graphics Editor Basics | `Shape` hierarchy, `ShapeEditor`, dynamic `Shape**` array, rubber-band drawing, [report](./Lab2/Lab2_IM-55_Матвіїв.Р.С.pdf) | [`Lab2/`](./Lab2/) | 6/6 |
| 3 | User Interface & Toolbar | `comctl32` Toolbar (`toolbar.bmp`), tooltips, `OnNotify` / `OnInitMenuPopup` sync, [report](./Lab3/Lab3_IM-55_Матвіїв.Р.С.pdf) | [`Lab3/`](./Lab3/) | 6/6 |
| 4 | Editor Architecture Refactoring | Unified `MyEditor`, multiple inheritance (`CubeShape`, `LineOOShape`), 6-tool UI, [report](./Lab4/Lab4_IM-55_Матвіїв.Р.С.pdf) | [`Lab4/`](./Lab4/) | 6/6 |
| 5 | Multi-Window UI & Persistence | Meyers' Singleton `MyEditor`, modeless `MyTable`, callbacks, selection/deletion & `objects.txt` I/O, [report](./Lab5/Lab5_IM-55_Матвіїв.Р.С.pdf) | [`Lab5/`](./Lab5/) | 9/9 |
| 6 | Multi-Process IPC System | 3 processes (`Lab6`, `Object2`, `Object3`), `WM_COPYDATA`, Clipboard, `std::mt19937`, `y = f(x)` plot, [report](./Lab6/Lab6_IM-55_Матвіїв.Р.С.pdf) | [`Lab6/`](./Lab6/) | 6/6 |
| MKW | Module Control Work | Multiple/virtual inheritance (`q1.cpp`), `std::map` (`q2.cpp`), Adapter pattern (`q3.cpp`), [report](./MKW/MKR_OOP_Var15_Matviiv_IM-55.pdf) | [`MKW/`](./MKW/) | 6/6 |
| RGR | 3D Graphics Viewer | 5-layer C++17 / Win32 GDI 3D engine, 5 procedural meshes, Wavefront `.obj` I/O, orbital camera, 6 unit tests, [report](./RGR/OOP_RGR_Var15_IM-55_Матвіїв.Р.С.pdf) | [`RGR/`](./RGR/) | 18/18 |

## Repository Structure

```text
.
├── Lab1/
│   ├── res/
│   │   └── resource.rc
│   ├── src/
│   │   ├── Lab1.cpp
│   │   ├── module1.cpp
│   │   ├── module1.h
│   │   ├── module2.cpp
│   │   ├── module2.h
│   │   └── resource.h
│   ├── Lab1_IM-55_Матвіїв.Р.С.pdf
│   └── Makefile
├── Lab2/
│   ├── res/
│   │   └── resource.rc
│   ├── src/
│   │   ├── Lab2.cpp
│   │   ├── editor.h
│   │   ├── resource.h
│   │   ├── shape.cpp
│   │   ├── shape.h
│   │   ├── shape_editor.cpp
│   │   └── shape_editor.h
│   ├── Lab2_IM-55_Матвіїв.Р.С.pdf
│   └── Makefile
├── Lab3/
│   ├── res/
│   │   ├── resource.rc
│   │   └── toolbar.bmp
│   ├── src/
│   │   ├── Lab3.cpp
│   │   ├── editor.h
│   │   ├── resource.h
│   │   ├── shape.cpp
│   │   ├── shape.h
│   │   ├── shape_editor.cpp
│   │   └── shape_editor.h
│   ├── Lab3_IM-55_Матвіїв.Р.С.pdf
│   └── Makefile
├── Lab4/
│   ├── res/
│   │   └── resource.rc
│   ├── src/
│   │   ├── Lab4.cpp
│   │   ├── editor.h
│   │   ├── my_editor.cpp
│   │   ├── my_editor.h
│   │   ├── resource.h
│   │   ├── shape.cpp
│   │   └── shape.h
│   ├── Lab4_IM-55_Матвіїв.Р.С.pdf
│   └── Makefile
├── Lab5/
│   ├── res/
│   │   └── resource.rc
│   ├── src/
│   │   ├── Lab5.cpp
│   │   ├── editor.h
│   │   ├── my_editor.cpp
│   │   ├── my_editor.h
│   │   ├── my_table.cpp
│   │   ├── my_table.h
│   │   ├── resource.h
│   │   ├── shape.cpp
│   │   └── shape.h
│   ├── Lab5_IM-55_Матвіїв.Р.С.pdf
│   ├── Makefile
│   └── objects.txt
├── Lab6/
│   ├── src/
│   │   ├── common/
│   │   │   └── ipc_protocol.h
│   │   ├── Lab6/
│   │   │   ├── Lab6.cpp
│   │   │   ├── resource.h
│   │   │   └── resource.rc
│   │   ├── Object2/
│   │   │   └── Object2.cpp
│   │   └── Object3/
│   │       └── Object3.cpp
│   ├── Lab6_IM-55_Матвіїв.Р.С.pdf
│   └── Makefile
├── MKW/
│   ├── Makefile
│   ├── MKR_OOP_Var15_Matviiv_IM-55.pdf
│   ├── q1.cpp
│   ├── q2.cpp
│   ├── q3.cpp
│   └── README.md
├── RGR/
│   ├── res/
│   │   └── resource.rc
│   ├── src/
│   │   ├── RGR.cpp
│   │   ├── camera.cpp
│   │   ├── camera.h
│   │   ├── diagnostics.cpp
│   │   ├── diagnostics.h
│   │   ├── math3d.cpp
│   │   ├── math3d.h
│   │   ├── mesh.cpp
│   │   ├── mesh.h
│   │   ├── obj_loader.cpp
│   │   ├── obj_loader.h
│   │   ├── renderer.cpp
│   │   ├── renderer.h
│   │   ├── resource.h
│   │   ├── scene.cpp
│   │   └── scene.h
│   ├── Makefile
│   ├── OOP_RGR_Var15_IM-55_Матвіїв.Р.С.pdf
│   └── README.md
├── .gitignore
└── README.md
```

## Tools & Standards

* **Language & API:** C++17, Win32 API (`gdi32`, `user32`, `comctl32`, `comdlg32`, Windows IPC)
* **Build System:** MinGW-w64 (`g++`, `windres`), GNU Make (`mingw32-make`) with static linking
* **Documentation & VCS:** PDF reports with UML class and `#include` diagrams, Git / GitHub

## Course Summary

* **Laboratory Works (1–6):** 39/39 (including bonus tasks in Lab 5)
* **Module Control Work (MKW):** 6/6 — 3 standalone C++17 tasks covering virtual inheritance, `std::map`, and the Adapter pattern
* **Calculation-Graphic Work (RGR):** 18/18 — standalone software 3D graphics viewer (`RGR3D.exe`) with 6/6 passing engine self-tests
* **Final Result:** 98/100 (course completed)