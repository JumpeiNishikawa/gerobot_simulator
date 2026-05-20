# AGENTS.md

## Project Overview

Car sickness model simulator for the gerobot (vomit robot) project.

## Tech Stack

- **C++ core** (C++20, CMake): model, features, signal generator, simulator, CSV I/O
- **pybind11**: Python binding for C++ core
- **Python UI** (PySide6 + pyqtgraph): GUI for scenario selection, parameter tuning, visualization

## Architecture

```
C++ core (carsick_core_lib)
  -> pybind11 binding (carsick_core Python module)
    -> Python UI (carsick_ui)
```

Python UI does NOT contain model logic. All computation is in C++ core (or its pure-Python fallback in bridge.py for development without building C++).

## Key Directories

- `core/include/carsick/` - C++ headers
- `core/src/` - C++ implementation
- `core/tests/` - Catch2 tests
- `bindings/` - pybind11 module
- `python/carsick_ui/` - PySide6 GUI
- `docs/` - specifications

## Build & Run

### C++ tests
```bash
cmake -B build -DBUILD_TESTS=ON -DBUILD_PYTHON=OFF
cmake --build build
ctest --test-dir build
```

### Python UI (development, no C++ build required)
```bash
pip install PySide6 pyqtgraph pandas
cd python && python -m carsick_ui.main
```

## Coding Rules

- Model logic belongs in C++ core only
- Arduino-portable functions: minimize std library dependency
- Parameters go in CarsickParams
- Sensor data uses SensorSample type
- Random scenarios must be seed-reproducible
