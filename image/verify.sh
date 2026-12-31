#!/bin/bash
# Check the actual flashable disk without mounting it or using loop devices.
set -euo pipefail
disk=dualityrf.img
sfdisk --verify "$disk"
sfdisk --json "$disk" | python3 -c '
import json, os, subprocess, sys
table = json.load(sys.stdin)["partitiontable"]
assert table["label"] == "dos" and table["sectorsize"] == 512
boot, root = table["partitions"]
assert int(boot["type"], 16) == 12 and boot["bootable"]
assert int(root["type"], 16) == 131
for part, source in [(boot, "boot.vfat"), (root, "root.ext4")]:
    size = part["size"] * 512
    assert size == os.path.getsize(source), source
    subprocess.run(["cmp", "-n", str(size), "-i", str(part["start"]*512)+":0",
                    "dualityrf.img", source], check=True)
'
id=$(sfdisk --disk-id "$disk")
id=${id#0x}
mtype -i boot.vfat ::config.txt | grep -Fx 'include dualityrf-dsi.txt'
for profile in dualityrf.env dualityrf-dsi.txt dualityrf-spi.txt; do
    mtype -i boot.vfat "::$profile" | cmp - "/opt/duality/files/$profile"
done
mtype -i boot.vfat ::dualityrf-dsi.txt | grep -Fx 'dtoverlay=vc4-kms-dsi-7inch,dsi0'
mtype -i boot.vfat ::dualityrf-spi.txt | grep -Fx 'dtoverlay=waveshare35b-v2,rotate=180,speed=16666667'
mdir -i boot.vfat ::overlays/vc4-kms-v3d.dtbo
mdir -i boot.vfat ::overlays/vc4-kms-dsi-7inch.dtbo
mtype -i boot.vfat ::cmdline.txt | grep -iF "root=PARTUUID=$id-02"
mdir -i boot.vfat ::overlays/waveshare35b-v2.dtbo
mdir -i boot.vfat ::bcm2712-rpi-5-b.dtb
mdir -i boot.vfat ::kernel_2712.img
e2fsck -fn root.ext4
debugfs -R 'stats' root.ext4 | grep -E '^Block size: +4096$'
debugfs -R 'cat /etc/fstab' root.ext4 | grep -iF "PARTUUID=$id-02"
debugfs -R 'stat /etc/systemd/system/multi-user.target.wants/dualityrf.service' root.ext4 | grep 'Type: symlink'
debugfs -R 'cat /usr/local/bin/duality_rf' root.ext4 | cmp - /opt/duality_rf
echo 'Verified Pi 5 boot files, partitions, filesystem, kiosk and ARM64 executable.'
