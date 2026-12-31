#!/bin/sh
# rpi-image-gen customize hook. All paths inside the target use the supplied root.
set -eu
root=${1:?missing target root}
cd /opt/duality/files
install -Dm755 /opt/duality_rf "$root/usr/local/bin/duality_rf"
install -Dm755 dualityrf-kiosk "$root/usr/local/bin/dualityrf-kiosk"
install -Dm755 dualityrf-grow "$root/usr/local/sbin/dualityrf-grow"
install -Dm644 -t "$root/etc/systemd/system" dualityrf.service dualityrf-grow.service
install -Dm644 dualityrf.conf "$root/etc/modprobe.d/dualityrf.conf"
install -Dm644 70-dualityrf.rules "$root/etc/udev/rules.d/70-dualityrf.rules"
install -Dm644 /opt/waveshare35b-v2.dtbo "$root/boot/firmware/overlays/waveshare35b-v2.dtbo"
install -Dm644 -t "$root/boot/firmware" dualityrf.env dualityrf-dsi.txt dualityrf-spi.txt
ln -sf /dev/null "$root/etc/systemd/system/getty@tty1.service"
ln -sf /dev/null "$root/etc/systemd/system/systemd-networkd-wait-online.service"

# Check the actual target libraries and device drivers before creating the disk.
file "$root/usr/local/bin/duality_rf" | grep -F 'ARM aarch64'
lib=/usr/lib/aarch64-linux-gnu
for name in /usr/local/bin/duality_rf "$lib/qt6/plugins/platforms/libqlinuxfb.so" \
    "$lib/qt6/plugins/platforms/libqeglfs.so" \
    "$lib/qt6/plugins/egldeviceintegrations/libqeglfs-kms-integration.so" \
    "$lib/SoapySDR/modules0.8/libHackRFSupport.so" "$lib/SoapySDR/modules0.8/librtlsdrSupport.so"; do
    chroot "$root" /lib/ld-linux-aarch64.so.1 --list "$name" >/dev/null
done
for module in fb_ili9486 ads7846; do
    find "$root/usr/lib/modules" -name "$module.ko*" | grep .
done
for utility in growpart resize2fs sfdisk findmnt partx; do
    chroot "$root" /bin/sh -ec 'command -v "$1"' check "$utility"
done
