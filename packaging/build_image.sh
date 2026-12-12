#!/bin/sh
# Builds a ready SD card image: Raspberry Pi OS Lite (64-bit) with TVgotchi installed.
# Run as root on an arm64 Linux machine, after build_deb.sh.
set -e
cd "$(dirname "$0")/.."
VERSION=$(cat VERSION)
COUNTRY=${WIFI_COUNTRY:?set WIFI_COUNTRY, for example SE}
DEB=$PWD/dist/tvgotchi_${VERSION}_all.deb
OUT=$PWD/dist/tvgotchi_${VERSION}_raspios-lite-arm64.img
WORK=$(mktemp -d "$PWD/dist/image.XXXXXX")
MNT=$WORK/mnt
LOOP=

cleanup() {
    umount -R "$MNT" 2>/dev/null || true
    [ -n "$LOOP" ] && losetup -d "$LOOP" 2>/dev/null || true
}
trap cleanup EXIT

URL=$(curl -fsSIL -o /dev/null -w '%{url_effective}' https://downloads.raspberrypi.com/raspios_lite_arm64_latest)
NAME=$(basename "$URL")
curl -fsSL -o "$WORK/$NAME" "$URL"
curl -fsSL -o "$WORK/$NAME.sha256" "$URL.sha256"
(cd "$WORK" && sha256sum -c "$NAME.sha256")
echo "Base image: $NAME"

xz -dc "$WORK/$NAME" > "$OUT"
rm "$WORK/$NAME"
truncate -s +1G "$OUT"
parted -s "$OUT" resizepart 2 100%
LOOP=$(losetup -Pf --show "$OUT")
e2fsck -fy "${LOOP}p2" || [ $? -le 1 ]
resize2fs "${LOOP}p2"

mkdir -p "$MNT"
mount "${LOOP}p2" "$MNT"
mount "${LOOP}p1" "$MNT/boot/firmware"
mount --rbind /dev "$MNT/dev"
mount --make-rslave "$MNT/dev"
mount -t proc proc "$MNT/proc"
mount -t sysfs sys "$MNT/sys"
mount -t tmpfs tmpfs "$MNT/run"

# Name lookups inside the image, and no services started while installing
mv "$MNT/etc/resolv.conf" "$WORK/resolv.conf.image"
cp -L /etc/resolv.conf "$MNT/etc/resolv.conf"
printf '#!/bin/sh\nexit 101\n' > "$MNT/usr/sbin/policy-rc.d"
chmod +x "$MNT/usr/sbin/policy-rc.d"

cp "$DEB" "$MNT/tmp/tvgotchi.deb"
chroot "$MNT" apt-get update
chroot "$MNT" env DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends /tmp/tvgotchi.deb

# Wi-Fi is blocked until a country is set
sed -i "1 s/\$/ cfg80211.ieee80211_regdom=$COUNTRY/" "$MNT/boot/firmware/cmdline.txt"
for state in "$MNT"/var/lib/systemd/rfkill/*:wlan; do
    if [ -f "$state" ]; then echo 0 > "$state"; fi
done
# No screen or keyboard: skip the first-boot question about creating a user
chroot "$MNT" systemctl mask userconfig.service

cat > "$MNT/boot/firmware/tvgotchi.txt" <<'OPTIONS'
# TVgotchi options. Edit on any computer, then start the TVgotchi again.
#   --partial     the screen is a V2 with partial refresh (movement)
#   --screen v1   older 2.7" screen
# Example:  OPTIONS=--partial
OPTIONS=
OPTIONS

# Check that it is all there and that the program starts
cat > "$MNT/tmp/check.py" <<'CHECK'
import threading, urllib.request, icalendar, recurring_ical_events, sgp4, gpiozero, spidev, lgpio
from tvgotchi.__main__ import make_server
from tvgotchi.game import Game
server = make_server(Game('/tmp/check.db'), '127.0.0.1', 8123)
threading.Thread(target=server.serve_forever, daemon=True).start()
png = urllib.request.urlopen('http://127.0.0.1:8123/screen.png').read()
assert png.startswith(b'\x89PNG')
server.shutdown()
print('TVgotchi starts in the image')
CHECK
chroot "$MNT" env PYTHONPATH=/usr/lib/tvgotchi:/usr/lib/tvgotchi/vendor python3 -B /tmp/check.py
chroot "$MNT" systemctl is-enabled tvgotchi.service
chroot "$MNT" systemd-analyze verify /usr/lib/systemd/system/tvgotchi-update.service
chroot "$MNT" env PYTHONPATH=/usr/lib/tvgotchi:/usr/lib/tvgotchi/vendor python3 -B -c 'from tvgotchi import update; print("version", update.current())'
grep -q '^dtparam=spi=on' "$MNT/boot/firmware/config.txt"

rm "$MNT/tmp/tvgotchi.deb" "$MNT/tmp/check.py" "$MNT/tmp/check.db" "$MNT/usr/sbin/policy-rc.d"
chroot "$MNT" apt-get clean
rm "$MNT/etc/resolv.conf"
mv "$WORK/resolv.conf.image" "$MNT/etc/resolv.conf"
cleanup
LOOP=
rm -rf "$WORK"
xz -T0 -f "$OUT"
