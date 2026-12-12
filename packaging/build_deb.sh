#!/bin/sh
# Builds dist/tvgotchi_<version>_all.deb. Needs git, pip and dpkg-deb.
set -e
cd "$(dirname "$0")/.."
VERSION=$(cat VERSION)
WORK=$(mktemp -d)
ROOT=$WORK/root
APP=$ROOT/usr/lib/tvgotchi
mkdir -p "$APP/vendor" "$ROOT/DEBIAN" "$ROOT/usr/lib/systemd/system" "$ROOT/etc/polkit-1/rules.d" "$ROOT/etc/default" dist

cp -r tvgotchi VERSION "$APP/"
find "$APP" -name __pycache__ -exec rm -rf {} +

# Pure Python libraries that are not (all) in Raspberry Pi OS
python3 -m pip install --quiet --target "$APP/vendor" --only-binary=:all: --platform any --python-version 3.11 \
    "icalendar>=5,<7" "recurring-ical-events>=2,<4"
rm -rf "$APP/vendor/bin"

# Screen driver from Waveshare
git clone --quiet --depth 1 --filter=blob:none --sparse https://github.com/waveshareteam/e-Paper.git "$WORK/epaper"
git -C "$WORK/epaper" sparse-checkout set RaspberryPi_JetsonNano/python/lib/waveshare_epd
cp -r "$WORK/epaper/RaspberryPi_JetsonNano/python/lib/waveshare_epd" "$APP/vendor/"

cp packaging/tvgotchi.service packaging/tvgotchi-update.service "$ROOT/usr/lib/systemd/system/"
cp packaging/50-tvgotchi.rules "$ROOT/etc/polkit-1/rules.d/"
cp packaging/default "$ROOT/etc/default/tvgotchi"
echo /etc/default/tvgotchi > "$ROOT/DEBIAN/conffiles"
sed "s/@VERSION@/$VERSION/" packaging/control > "$ROOT/DEBIAN/control"
install -m 755 packaging/postinst packaging/prerm "$ROOT/DEBIAN/"
install -Dm 644 LICENSE "$ROOT/usr/share/doc/tvgotchi/copyright"
chmod -R u=rwX,go=rX "$ROOT"
dpkg-deb --build --root-owner-group "$ROOT" "dist/tvgotchi_${VERSION}_all.deb"
rm -rf "$WORK"
