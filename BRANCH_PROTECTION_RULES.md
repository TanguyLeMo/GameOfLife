# Branch Protection Rules Configuration

This document describes the required branch protection rules for the Game-Of-Life repository.

## Overview

To ensure code quality and successful builds, the following branch protection rules are enforced on the `main` and `dev` branches:

## Required Settings

### 1. Require Status Checks to Pass Before Merging

**Enabled Workflows:**
- `CMake Build` (`.github/workflows/cmake-build.yml`)
  - **Purpose**: Verifies the project builds successfully on Linux, macOS, and Windows
  - **Failure Impact**: PR cannot be merged if this workflow fails
  - **Required Checks**:
    - build (ubuntu-latest)
    - build (macos-latest)
    - build (windows-latest)

- `Repository Checks` (`.github/workflows/test.yml`)
  - **Purpose**: Ensures critical repository files are present
  - **Failure Impact**: PR cannot be merged if this check fails

### 2. Configuration Steps (GitHub UI)

To manually apply these rules via GitHub:

1. Navigate to **Settings** → **Branches**
2. Under **Branch protection rules**, select or create rule for:
   - Pattern: `main`
   - Pattern: `dev`

3. For each branch pattern, enable:
   - ✓ **Require status checks to pass before merging**
     - Search for and select: `CMake Build`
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
      "build (ubuntu-latest)",
      "build (macos-latest)",
      "build (windows-latest)",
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
      "build (ubuntu-latest)",
      "build (macos-latest)",
      "build (windows-latest)",
      "Repository Checks"
    ]
  }
}
EOF
```

## Workflow Verification

### CMake Build Workflow Details

The CMake Build workflow validates:

1. **Platform Coverage**
   - Ubuntu Linux (latest)
   - macOS (latest)
   - Windows (latest)

2. **Build Configuration**
   - CMake configuration: Release mode
   - Features enabled: OpenMP, MPI
   - Build verification: Confirms executable creation

3. **Failure Reasons**
   - Compilation errors
   - Missing dependencies
   - CMake configuration failures
   - Executable not created

### How to Debug Workflow Failures

If your PR fails the CMake Build check:

1. **Check the logs**: Click on the failing workflow in the PR to see detailed logs
2. **Build locally**: Follow the build instructions in CONTRIBUTING.md
3. **Common issues**:
   - Missing C++23 compiler support
   - Outdated CMake (minimum 3.24)
   - Missing OpenMP libraries
   - OpenGL/GLUT not installed on Linux
4. **Fix and retry**: Push corrections to your branch; the workflow auto-retriggers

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

- Ensure `.github/workflows/cmake-build.yml` and `.github/workflows/test.yml` are present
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
