#!/usr/bin/env bash
# Build the same image locally and on the native GitHub ARM64 runner.
set -euo pipefail
cd "$(dirname "$0")/.."
jobs=${JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || { echo 'JOBS must be a positive integer' >&2; exit 2; }
revision=$(git rev-parse --short=12 HEAD)
if [[ -n $(git status --porcelain -- image src assets CMakeLists.txt scripts/build-pi-image.sh) ]]; then
    revision+=-dirty
fi
name=dualityrf-pi5-arm64-$revision.img.xz
out=dist/pi
mkdir -p "$out"
tmp=$(mktemp -d "$out/.build.XXXXXX")
trap 'rm -rf -- "$tmp"' EXIT

# Multi-stage build leaves the toolchain and source outside the SD image.
docker build --build-arg "JOBS=$jobs" --iidfile "$tmp/builder" -f image/Dockerfile .
# mmdebstrap mounts devpts, proc and sysfs inside its private namespace.
options=(--rm --cap-add=SYS_ADMIN)
if [[ ${PI_IMAGE_UNCONFINED_APPARMOR:-0} == 1 ]]; then
    options+=(--security-opt=apparmor=unconfined)
fi
docker run "${options[@]}" "$(cat "$tmp/builder")" > "$tmp/$name"
xz --test "$tmp/$name"
(cd "$tmp" && sha256sum "$name" > "$name.sha256")
mv "$tmp/$name" "$tmp/$name.sha256" "$out/"
echo "Flash $out/$name"
if [[ -n ${GITHUB_OUTPUT:-} ]]; then
    echo "image=$out/$name" >> "$GITHUB_OUTPUT"
fi
