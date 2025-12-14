# Contributing to Game-Of-Life

Thank you for your interest in contributing to the Game-Of-Life project! This document provides guidelines and requirements for contributing.

## Getting Started

### Prerequisites

Before you begin, ensure you have the following tools installed:

- **CMake** (version 3.24 or higher)
- **C++ Compiler** supporting C++23 standard
- **Ninja** (recommended build generator)
- **Git**

#### Platform-Specific Setup

**macOS:**
```bash
brew install cmake ninja libomp open-mpi freeglut
```

- **Ubuntu/Debian:**
```bash
sudo apt-get update
sudo apt-get install cmake ninja-build libomp-dev libopenmpi-dev \
  libgl1-mesa-dev libglu1-mesa-dev freeglut3-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev
```

**Windows:**
```powershell
choco install cmake ninja libomp
# or download installers from official websites
```

### Building Locally

To build the project locally before submitting changes:

```bash
# Navigate to the project root
cd Game-Of-Life

# Create and configure the build directory
cmake -S GameOfLife -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug

# Build the project
cmake --build build
```

The executable will be created at `build/GameOfLife` (Linux/macOS) or `build\GameOfLife.exe` (Windows).

### Build with Optional Features

The project supports the following build options:

```bash
# Enable OpenMP (default: ON)
cmake -S GameOfLife -B build -DENABLE_OPENMP=ON

# Enable MPI (default: ON)
cmake -S GameOfLife -B build -DENABLE_MPI=ON
```

## Contribution Workflow

### 1. Fork and Clone

```bash
git clone https://github.com/KN-PACO/Game-Of-Life.git
cd Game-Of-Life
```

### 2. Create a Feature Branch

```bash
git checkout -b feature/your-feature-name
# or for bug fixes:
git checkout -b fix/your-bug-fix
```

Branch naming conventions:
- Feature branches: `feature/description`
- Bug fixes: `fix/description`
- Documentation: `docs/description`
- Issue-based: `<issue-number>-description`

### 3. Make Your Changes

- Keep commits atomic and well-documented
- Follow the existing code style
- Ensure your code builds successfully locally

### 4. Build Verification (Critical)

**Before submitting a pull request, you MUST verify the project builds successfully:**

```bash
# Clean build
rm -rf build
cmake -S GameOfLife -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Verify the executable was created:
```bash
# Linux/macOS
test -f build/GameOfLife && echo "✓ Build successful" || echo "✗ Build failed"

# Windows
if (Test-Path build\Release\GameOfLife.exe) { Write-Host "Build successful" }
```

### 5. Push and Create a Pull Request

```bash
git push origin feature/your-feature-name
```

Then create a pull request to either `main` or `dev` branch on GitHub.

## Continuous Integration Requirements

### Mandatory Build Verification

**All pull requests to `main` or `dev` branches MUST pass the CMake Build workflow before they can be merged.**

The workflow automatically:

✓ Builds the project on **Linux, macOS, and Windows**
✓ Verifies the executable is successfully created
✓ Runs on every push and pull request
✓ Blocks merging if the build fails

#### Workflow Details

The CMake Build workflow (`cmake-build.yml`):
- Triggers on PRs targeting `main` and `dev` branches
- Builds with Release configuration
- Tests on all three major platforms
- Requires successful completion before PR merge is permitted

**If your PR fails the CMake Build check:**

1. Pull the latest changes from the target branch
2. Rebuild locally and verify it passes
3. Fix any compilation errors
4. Push the fixes to your branch
5. The workflow will automatically re-run

### Platform-Specific Build Notes

- **Linux**: Uses Unix Makefiles
- **macOS**: Uses Ninja generator, includes Homebrew libomp
- **Windows**: Uses Ninja generator with MSVC/clang

## Code Quality Guidelines

- Write clear, descriptive commit messages
- Keep functions and classes focused and testable
- Comment complex logic appropriately
- Update documentation for API changes

## Testing

Currently, the project validation focuses on successful compilation and executable creation across all platforms. Future versions may include unit tests.

## Reporting Issues

When reporting bugs, please include:
- Operating system and version
- CMake version
- Compiler information (`gcc --version`, `clang --version`, `cl.exe /?`)
- Steps to reproduce
- Expected vs. actual behavior

## Questions?

Feel free to:
- Create an issue on GitHub
- Check existing documentation in the `protokoll/` directory
- Review the CMakeLists.txt for build configuration details

## Thank You!

We appreciate your contributions to making Game-Of-Life better!
