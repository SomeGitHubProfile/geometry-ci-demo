# Geometry Coverage

Minimal HTML/JSON coverage report generator for a single CMake build directory using GCC/MinGW and gcovr 8.9.

## Installation

From the `tools/coverage` directory (with active venv):

```powershell
python -m pip install -r requirements.txt
```

## Usage

From the `tools/coverage` directory (with active venv):

```powershell
python -m src generate --build-dir ../../build/<preset-build-dir>
```

By default, the configuration is read from `coverage-config.json` in `tools/coverage`. You can specify a different file via `--config` and pass `gcov.exe` via `--gcov-executable`.

Reports are generated inside the specified build directory:

```text
<build-dir>/coverage-report/
  index.html                # overview of all project files
  index.<source-file>.html  # line-by-line coverage details for each file
  coverage.json
  inventory.json
```

The project root is retrieved from `CMAKE_HOME_DIRECTORY` in `CMakeCache.txt`. By default, `gcov` is searched for next to the compiler specified in `CMAKE_CXX_COMPILER`.

On each run, the existing `coverage-report` directory of the selected preset is deleted prior to generation. Stale HTML pages and files from previous runs are not left behind. All other files in the build directory remain untouched.

In `index.html`, single-click a source file name to open its line-by-line report. Uncovered lines will be highlighted on the source page. This uses `gcovr --html-details`, which generates both the main overview and individual detail pages simultaneously.
