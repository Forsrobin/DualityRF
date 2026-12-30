#!/usr/bin/env bash
# Build the same image locally and on the native GitHub ARM64 runner.
set -euo pipefail
cd "$(dirname "$0")/.."
jobs=${JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || { echo 'JOBS must be a positive integer' >&2; exit 2; }
version=$(sed -nE 's/^project\(DualityRF VERSION ([0-9]+\.[0-9]+\.[0-9]+) .*/\1/p' CMakeLists.txt)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo 'Missing project version in CMakeLists.txt' >&2; exit 2; }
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
docker run "${options[@]}" "$(cat "$tmp/builder")" > "$tmp/image.img.xz"
xz --test "$tmp/image.img.xz"
# Use completion time so the newest verified build is easy to identify.
name="dualityrf-pi5-arm64-v${version}-$(date -u +%Y-%m-%d_%H-%M-%SZ).img.xz"
mv "$tmp/image.img.xz" "$tmp/$name"
(cd "$tmp" && sha256sum "$name" > "$name.sha256")
# Publish the image last. Hard links never replace a same-second build.
ln "$tmp/$name.sha256" "$out/$name.sha256"
ln "$tmp/$name" "$out/$name"
echo "Flash $out/$name"
if [[ -n ${GITHUB_OUTPUT:-} ]]; then
    echo "image=$out/$name" >> "$GITHUB_OUTPUT"
fi
