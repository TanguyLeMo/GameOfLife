# GitHub Actions Workflows

This directory contains GitHub Actions CI/CD workflows for the Game-Of-Life project.

## Workflows

- **Build - Linux (CUDA off)**: Release/Debug build on Ubuntu with OpenMP + MPI and CUDA disabled. Status check: `Build - Linux (CUDA off) / build-linux`.
- **Build - macOS (CUDA off)**: Release/Debug build on macOS with OpenMP + MPI and CUDA disabled. Status check: `Build - macOS (CUDA off) / build-macos`.
- **Build - Windows (CUDA off)**: Release/Debug build on Windows with OpenMP + MPI and CUDA disabled. Status check: `Build - Windows (CUDA off) / build-windows`.
- **Build - Linux (CUDA on)**: Compile-only CUDA-enabled build on Ubuntu to validate CUDA toolchain presence. Status check: `Build - Linux (CUDA on) / build-linux-cuda`.
- **Build - Windows (CUDA on)**: Compile-only CUDA-enabled build on Windows (toolkit installed via Chocolatey). Status check: `Build - Windows (CUDA on) / build-windows-cuda`.
- **Memcheck - Linux (Valgrind)**: Dedicated Valgrind run on Ubuntu; build uses CUDA disabled. Status check: `Memcheck - Linux (Valgrind) / valgrind-linux`.

All workflows trigger on push/PR to `main` and `develop`, plus manual `workflow_dispatch` with optional `build_type` input.

## Adding New Workflows

1. Create `.yml` file in this directory.
2. Update this README with workflow details and expected status-check names.
3. If it should block PRs, add it to branch protection rules (see BRANCH_PROTECTION_RULES.md).

## Implementation Notes

### Git Checkout Strategy

All workflows use native `git` commands for checkout instead of external actions to comply with repository constraints that require all actions to be from KN-PACO organization:

```yaml
- name: Checkout code
  run: |
    git init
    git remote add origin https://x-access-token:${{ secrets.GITHUB_TOKEN }}@github.com/${{ github.repository }}.git
    git fetch origin ${{ github.ref }}
    git checkout FETCH_HEAD
```

This approach:
- ✓ Works with any branch or PR
- ✓ Doesn't require external actions
- ✓ Is compatible with repository constraints
- ✓ Uses automatic `GITHUB_TOKEN` for authentication
- ✓ No manual credential setup required

## Troubleshooting Workflows

- **Workflow not running?** Check that file is named `*.yml` and has valid syntax.
- **Status check not appearing?** The workflow must have run at least once.
- **Permission denied errors?** Check GitHub Actions secrets and runner permissions.
- **Git checkout failures?** Ensure the runner has git installed (included by default).
- **Build failures?** See CONTRIBUTING.md for local build verification steps.

For detailed configuration, see `../../BRANCH_PROTECTION_RULES.md`.
