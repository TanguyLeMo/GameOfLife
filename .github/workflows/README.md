# GitHub Actions Workflows

This directory contains GitHub Actions CI/CD workflows for the Game-Of-Life project.

## Workflows

### cmake-build.yml
**Purpose**: Verify CMake builds project successfully across all platforms

- **Trigger**: On PR/push to `main`, `dev`, or `25-*` branches
- **Runs on**: Ubuntu, macOS, Windows (latest versions)
- **Steps**:
  1. Install platform-specific build dependencies
  2. Configure CMake with Release settings
  3. Build the project
  4. Verify executable was created successfully

**Status Check Name**: `build (os-name)`

**Required for merging**: ✓ YES (on `main` and `dev`)

---

## Adding New Workflows

When adding new workflows:

1. Create `.yml` file in this directory
2. Update this README with workflow details
3. If it should block PRs, add to branch protection rules (see BRANCH_PROTECTION_RULES.md)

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

- **Workflow not running?** Check that file is named `*.yml` and has valid syntax
- **Status check not appearing?** The workflow must have run at least once
- **Permission denied errors?** Check GitHub Actions secrets and runner permissions
- **Git checkout failures?** Ensure the runner has git installed (included by default)
- **Build failures?** See CONTRIBUTING.md for local build verification steps

For detailed configuration, see `../../BRANCH_PROTECTION_RULES.md`
