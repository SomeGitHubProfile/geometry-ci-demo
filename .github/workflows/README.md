# CI/CD Pipeline

Automated continuous integration and delivery pipeline built with GitHub Actions. It enforces commit message conventions, compiles the C++/Qt application across Windows, Linux, and macOS, runs unit tests with code coverage, and packages standalone release artifacts.

## Workflow Overview

The pipeline is triggered on every `push` and `pull_request` event and consists of two main stages:

1. **Commitlint (`lint`)**: validates commit message formatting using a custom commitlint configuration.
2. **Cross-Platform Matrix (`platforms`)**: calls a reusable workflow (`platform-pipeline.yml`) in parallel for three target environments (`fail-fast: false`):

| Platform | Runner | CMake Preset | Qt Architecture | Coverage |
| :--- | :--- | :--- | :--- | :---: |
| `windows-x64` | `windows-latest` | `ci-windows` | `win64_llvm_mingw` | No |
| `linux-x64` | `ubuntu-latest` | `ci-linux` | `linux_gcc_64` | Yes |
| `macos` | `macos-latest` | `ci-macos` | `clang_64` | No |

## Platform Pipeline Jobs

Each platform executes three sequential jobs, sharing state via compressed build tree artifacts:

### 1. Build (`build`)
* Sets up Qt `6.12.0`, CMake `4.3.1`, and Ninja `1.13.2`.
* Configures and compiles the project using CMake presets.
* Compresses the build directory into `build-<platform>.tar.gz` and uploads it as an intermediate artifact (1-day retention).
* Uploads CMake configuration logs as diagnostics on every run (7-day retention).

### 2. Test (`test`)
* Restores the compiled build tree from the previous job.
* Executes `ctest` and generates a JUnit XML report (`test-reports/results.xml`).
* *(Linux only)* Generates a code coverage report via `tools/coverage`.
* Uploads test logs, JUnit reports, and coverage data (14-day retention).

### 3. Deploy (`deploy`)
* Restores the build tree and builds the `geometry_deploy` target to bundle Qt runtime dependencies.
* Packages the application binaries (excluding test executables) into `geometry-<platform>.zip`.
* Uploads the final release archive (30-day retention).

## Composite Actions

To avoid code duplication across jobs, environment and artifact operations are encapsulated into local composite actions under `.github/actions/`:
* `setup-build-environment`: Installs Python, CMake, Ninja, Qt (with caching), and configures system `PATH`.
* `save-build-tree` / `restore-build-tree`: Archives and extracts the CMake build directory between jobs using `cmake -E tar`.
