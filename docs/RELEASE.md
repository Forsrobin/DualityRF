# Release & Versioning

To publish from `main`, open [Actions → Release](https://github.com/Forsrobin/DualityRF/actions/workflows/release.yml),
select **Run workflow**, choose **main** and confirm. A push to `main` runs the
normal checks only. The existing `release` and `release/**` branch triggers also
run the release pipeline.

Each new [GitHub Release](https://github.com/Forsrobin/DualityRF/releases) includes
two Linux packages, a [Raspberry Pi 5 SD image](PI_IMAGE.md) and a SHA-256 checksum
for each download.

- [Overview](#overview)
- [Conventional Commits](#conventional-commits)
- [Semantic versioning strategy](#semantic-versioning-strategy)
- [The release pipeline](#the-release-pipeline)
- [Build environment](#build-environment)
- [Developer workflow](#developer-workflow)
- [Files](#files)

---

## Overview

The single source of truth for the application version is the top-level
`CMakeLists.txt`:

```cmake
project(DualityRF VERSION 2.0.0 LANGUAGES CXX)
```

That value is compiled into the app via `src/core/Version.h.in`
(`@PROJECT_VERSION@`). The pipeline reads the previous release from git tags,
computes the next version from Conventional Commits, builds, publishes, then
writes the new version back into `CMakeLists.txt`.

## Conventional Commits

Only three commit types are allowed. The format is:

```
<type>[!]: <description>
```

| Part | Rule |
| --- | --- |
| `<type>` | one of `feat`, `fix`, `chore` |
| `!` | optional; marks a **breaking change** |
| `:` | required |
| `<description>` | required |

Examples:

```
feat: add SDR recording
fix: prevent startup crash
chore: update dependencies
feat!: redesign configuration format
fix!: remove deprecated API
```

Enforcement happens in two places, so bad commits are caught locally **and**
can't be merged even if the local hook is bypassed:

- **Locally** — a Husky `commit-msg` hook runs `commitlint`
  (`.husky/commit-msg`, `commitlint.config.js`).
- **In CI** — the [`Commit Lint`](../.github/workflows/commitlint.yml) workflow
  re-validates every commit on pull requests and on pushes to `release/*` / `main`.

## Semantic versioning strategy

`scripts/next-version.sh` calculates the next version. It takes the base version
from the newest `vX.Y.Z` tag (falling back to the `CMakeLists.txt` version for
the very first release) and inspects every commit since that tag.

Bump priority — the **highest** matching rule wins:

| Priority | Trigger | Result |
| --- | --- | --- |
| 1. Major | any commit with `!` (or a `BREAKING CHANGE:` footer) | `X+1.0.0` |
| 2. Minor | any `feat` | `X.Y+1.0` |
| 3. Patch | any `fix` or `chore` | `X.Y.Z+1` |
| — | nothing relevant | no release |

Worked examples from `1.3.3`:

```
fix: added logging          → 1.3.4
feat: added SDR scanning     → 1.4.0
chore: update documentation  → 1.3.4
feat!: redesign project      → 2.0.0
fix!: remove deprecated conf → 2.0.0
```

## The release pipeline

The [Release workflow](../.github/workflows/release.yml) has five jobs.

1. **`version`** — full-history checkout, runs `next-version.sh`, and exposes
   `bump`, `version`, `tag`, `previous` as job outputs. It is skipped for the
   pipeline's own version-bump commit (guarded by the commit-message prefix).
2. **`build`** compiles the Linux packages on x86_64 and ARM64. Each runner sets
   the calculated version in its checkout before compiling and uploads
   `dualityrf-<version>-linux-<arch>.tar.gz` with its checksum.
3. **`pi-image`** runs in parallel on a separate ARM64 runner. It sets the same
   version and runs `scripts/build-pi-image.sh`. The job packages the verified
   image as `dualityrf-<version>-pi5-arm64.img.xz` with its checksum.
4. **`release`** waits for both build jobs, downloads all three artifacts,
   verifies their checksums and generates release notes. The GitHub Release at
   `vX.Y.Z` has six attached files. A failed build or checksum stops publication.
5. **`sync-version`** writes the released version to `CMakeLists.txt` and
   `package.json`. It commits `chore: release vX.Y.Z [skip ci]` on the selected
   branch and syncs `main` if a separate release branch was used.

If the version calculation finds no qualifying changes, the workflow skips
building and publishing. The manual trigger follows the same version rules.

### No re-trigger loop

The sync commit is pushed with the built-in `GITHUB_TOKEN`, and GitHub does not
start new workflow runs from `GITHUB_TOKEN` pushes. As belt-and-suspenders the
commit carries `[skip ci]` and the `version` job also skips any
`chore: release v…` head commit.

## Build environment

The composite action
[`.github/actions/setup-build`](../.github/actions/setup-build/action.yml)
prepares each runner from scratch (nothing is assumed pre-installed) and is
shared by both matrix legs. It:

- installs `build-essential`, `cmake`, `ninja-build`, `pkg-config`, `ccache`,
  `qt6-base-dev` (+dev-tools), `libsoapysdr-dev`, `soapysdr-tools`,
  `libfftw3-dev`, and the SoapySDR device modules (HackRF, RTL-SDR);
- restores/saves a per-architecture **ccache** to cut rebuild times;
- **verifies** the toolchain before compiling: `qmake6 --version` + the Qt6
  Widgets CMake package, `SoapySDRUtil --info` + `pkg-config SoapySDR`, and
  `pkg-config fftw3f`. A missing dependency fails the job before the build.

> **ARM64 runners:** the pipeline uses GitHub's native `ubuntu-24.04-arm`
> hosted runners (free for public repositories). For a private repository,
> enable Arm64 hosted runners or swap that matrix leg for a QEMU/`docker`
> cross-build.

## Developer workflow

1. Install the local hooks once:
   ```bash
   npm install    # runs "prepare" → installs the Husky commit-msg hook
   ```
2. Branch, commit using Conventional Commits, open a PR. The `Commit Lint`
   check must pass.
3. Merge into `main`. When ready to publish, run **Actions → Release → Run workflow**
   with `main` selected.
4. Download the packages or SD image from **Releases → Assets**. Verify your
   chosen file by running `sha256sum --check <filename>.sha256` in the same directory.

## Files

| Path | Purpose |
| --- | --- |
| `.github/workflows/release.yml` | Version → build → release → sync pipeline |
| `scripts/build-pi-image.sh` | Build and verify the Raspberry Pi 5 SD image |
| `.github/workflows/commitlint.yml` | Conventional Commit enforcement in CI |
| `.github/actions/setup-build/action.yml` | Composite: install + verify + cache toolchain |
| `scripts/next-version.sh` | Compute next semver from commits |
| `scripts/release-notes.sh` | Categorized release notes from commits |
| `scripts/bump-version.sh` | Write the new version into `CMakeLists.txt` + `package.json` |
| `commitlint.config.js` | Allowed types (`feat`/`fix`/`chore`) + rules |
| `.husky/commit-msg` | Local commit-message validation hook |
