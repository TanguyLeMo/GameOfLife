# Branch Protection Rules Configuration

This document describes the required branch protection rules for the Game-Of-Life repository.

## Overview

To ensure code quality and successful builds, the following branch protection rules are enforced on the `main` and `dev` branches:

## Required Settings

### 1. Require Status Checks to Pass Before Merging

**Enabled Workflows:**
- `Build - Linux (CUDA off)` (`.github/workflows/cmake-build-linux.yml`)
  - **Purpose**: Release/Debug build validation on Ubuntu with CUDA disabled
  - **Required Check**: `Build - Linux (CUDA off) / build-linux`

- `Build - macOS (CUDA off)` (`.github/workflows/cmake-build-macos.yml`)
  - **Purpose**: Release/Debug build validation on macOS with CUDA disabled
  - **Required Check**: `Build - macOS (CUDA off) / build-macos`

- `Build - Windows (CUDA off)` (`.github/workflows/cmake-build-windows.yml`)
  - **Purpose**: Release/Debug build validation on Windows with CUDA disabled
  - **Required Check**: `Build - Windows (CUDA off) / build-windows`

- `Build - Linux (CUDA on)` (`.github/workflows/cmake-build-linux-cuda.yml`)
  - **Purpose**: Compile-only CUDA-enabled build on Ubuntu to verify CUDA toolchain setup
  - **Required Check**: `Build - Linux (CUDA on) / build-linux-cuda`

- `Build - Windows (CUDA on)` (`.github/workflows/cmake-build-windows-cuda.yml`)
  - **Purpose**: Compile-only CUDA-enabled build on Windows to verify CUDA toolkit integration
  - **Required Check**: `Build - Windows (CUDA on) / build-windows-cuda`

- `Memcheck - Linux (Valgrind)` (`.github/workflows/valgrind-linux.yml`)
  - **Purpose**: Dedicated Valgrind memory checks on Ubuntu (CUDA disabled)
  - **Required Check**: `Memcheck - Linux (Valgrind) / valgrind-linux`

- `Repository Checks` (`.github/workflows/test.yml`)
  - **Purpose**: Ensures critical repository files are present
  - **Failure Impact**: PR cannot be merged if this check fails

### 2. Configuration Steps (GitHub UI)

To manually apply these rules via GitHub:

1. Navigate to **Settings** → **Branches**
2. Under **Branch protection rules**, select or create rule for:
  - Pattern: `main`
  - Pattern: `dev` (or `develop` if the branch is named accordingly)

3. For each branch pattern, enable:
  - ✓ **Require status checks to pass before merging**
    - Search for and select: the six build/memory workflows listed above
    - Search for and select: `Repository Checks`
  - ✓ **Require branches to be up to date before merging**
  - ✓ **Require code reviews before merging** (optional, recommended: 1 approval)
  - ✓ **Require conversation resolution before merging** (optional)

### 3. Using GitHub CLI (Alternative)

If you have administrative access and prefer using the CLI:

```bash
# For main branch
gh api repos/KN-PACO/Game-Of-Life/rules --input - << 'EOF'
{
  "name": "Protect main",
  "type": "branch",
  "pattern": "main",
  "required_status_checks": {
    "strict": true,
    "contexts": [
      "Build - Linux (CUDA off) / build-linux",
      "Build - macOS (CUDA off) / build-macos",
      "Build - Windows (CUDA off) / build-windows",
      "Build - Linux (CUDA on) / build-linux-cuda",
      "Build - Windows (CUDA on) / build-windows-cuda",
      "Memcheck - Linux (Valgrind) / valgrind-linux",
      "Repository Checks"
    ]
  }
}
EOF

# For dev branch
gh api repos/KN-PACO/Game-Of-Life/rules --input - << 'EOF'
{
  "name": "Protect dev",
  "type": "branch",
  "pattern": "dev",
  "required_status_checks": {
    "strict": true,
    "contexts": [
      "Build - Linux (CUDA off) / build-linux",
      "Build - macOS (CUDA off) / build-macos",
      "Build - Windows (CUDA off) / build-windows",
      "Build - Linux (CUDA on) / build-linux-cuda",
      "Build - Windows (CUDA on) / build-windows-cuda",
      "Memcheck - Linux (Valgrind) / valgrind-linux",
      "Repository Checks"
    ]
  }
}
EOF
```

## Workflow Verification

### Build and Valgrind Workflow Details

The build workflows validate:

1. **Platform Coverage**
  - Ubuntu Linux (CUDA off and CUDA on)
  - macOS (CUDA off)
  - Windows (CUDA off and CUDA on)
  - Ubuntu Linux Valgrind (CUDA off)

2. **Build Configuration**
  - Default `Release` build; override via `build_type` input when dispatched manually
  - Features enabled: OpenMP and MPI across all builds; CUDA toggled per workflow
  - Build verification: Confirms executable creation (build workflows only)

3. **Failure Reasons**
  - Compilation errors or missing toolchains (including CUDA setup)
  - Missing dependencies (OpenMP, MPI, OpenGL/GLUT)
  - CMake configuration failures
  - Executable not created (build workflows)
  - Valgrind memory errors (Valgrind workflow)

### How to Debug Workflow Failures

If a workflow fails:

1. **Check the logs**: Click on the failing workflow in the PR to see detailed logs.
2. **Build locally**: Follow the build instructions in CONTRIBUTING.md; for CUDA builds ensure the NVIDIA toolkit is installed.
3. **Common issues**:
  - Missing C++23 compiler support
  - Outdated CMake (minimum 3.24)
  - Missing OpenMP libraries
  - OpenGL/GLUT not installed on Linux
  - CUDA toolkit not installed or `nvcc` not in PATH (CUDA workflows)
4. **Fix and retry**: Push corrections to your branch; the workflow auto-retriggers.

## Protected Branches

### main
- **Purpose**: Production-ready releases
- **Protection Level**: Highest
- **Requirements**: All workflows pass + branch up-to-date

### dev
- **Purpose**: Development and integration
- **Protection Level**: High
- **Requirements**: All workflows pass + branch up-to-date

## Disabling Rules (If Needed)

⚠️ **Only repository administrators can:**
- Temporarily disable branch protection
- Force push to protected branches (with bypass setting enabled)

This should only be done in exceptional circumstances.

## Troubleshooting

### Workflow Not Showing in Status Checks

- Ensure build and Valgrind workflow files are present under `.github/workflows/` along with `.github/workflows/test.yml`
- Wait 1-2 minutes after pushing for workflows to appear
- Check the "Actions" tab to see workflow history

### Status Checks Not Evaluating

- The workflow must have run successfully at least once on the branch
- For new branches, the first run establishes the baseline

### Merge Button Still Disabled

1. Ensure all required status checks are green
2. Check that your branch is up-to-date with the target branch
3. If applicable, wait for required reviews
4. Refresh the page (browser cache issue)

## Future Enhancements

Potential additions to branch protection rules:
- Require signed commits
- Enforce code review dismissal on new commits
- Auto-delete head branches after merge
- Require CODEOWNERS approval
