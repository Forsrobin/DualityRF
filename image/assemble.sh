#!/bin/bash
# Keep stdout exclusively for the compressed image. No host filesystems,
# Docker socket or block devices are passed to the build container.
set -euo pipefail

mkdir -p /work
./rpi-image-gen build -S /opt/duality -c pi5.yaml -B /work >&2
cd /work/output
/opt/duality/verify.sh >&2
exec xz --threads=2 -3 --stdout dualityrf.img
