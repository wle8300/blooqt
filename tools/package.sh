#!/bin/bash
# Build a local, relocatable Apple silicon .app with a dynamically linked Qt runtime.
set -euo pipefail
name=$1
binary=$2
dest=$3
bundle=$(mktemp -d "$BQT_CACHE/pack.XXXXXXXX")
contents="$bundle/$name.app/Contents"
mkdir -p "$contents"/{MacOS,Frameworks,Resources,PlugIns/platforms}
cp "$binary" "$contents/MacOS/$name"
cat > "$contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>$name</string>
<key>CFBundleName</key><string>$name</string>
<key>CFBundleIdentifier</key><string>local.bloodqt.$name</string>
<key>CFBundleVersion</key><string>11</string>
<key>CFBundleShortVersionString</key><string>0.11</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>LSMinimumSystemVersion</key><string>15.0</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
printf '[Paths]\nPlugins = PlugIns\n' > "$contents/Resources/qt.conf"
cp -RX notices "$contents/Resources/"
copy_arm() {
    if [[ "$(lipo -archs "$1")" == arm64 ]]; then
        cp "$1" "$2"
    else
        lipo "$1" -thin arm64 -output "$2"
    fi
    chmod +x "$2"
}
# Qt Quick itself links the QtQml libraries even with no QML engine or source files.
for module in Core DBus Gui Network OpenGL Qml QmlMeta QmlModels QmlWorkerScript Quick; do
    lib=Qt$module
    src="$QT_ROOT/lib/$lib.framework/Versions/A"
    dst="$contents/Frameworks/$lib.framework"
    mkdir -p "$dst/Versions/A/Resources"
    cp "$src/Resources/Info.plist" "$dst/Versions/A/Resources/"
    if [[ -f "$src/Resources/PrivacyInfo.xcprivacy" ]]; then
        cp "$src/Resources/PrivacyInfo.xcprivacy" "$dst/Versions/A/Resources/"
    fi
    copy_arm "$src/$lib" "$dst/Versions/A/$lib"
    ln -s A "$dst/Versions/Current"
    ln -s Versions/Current/Resources "$dst/Resources"
    ln -s "Versions/Current/$lib" "$dst/$lib"
    codesign -fs - "$dst"
done
for plugin in qcocoa qoffscreen; do
    file="lib$plugin.dylib"
    copy_arm "$QT_ROOT/plugins/platforms/$file" "$contents/PlugIns/platforms/$file"
    codesign -fs - "$contents/PlugIns/platforms/$file"
done
codesign -fs - "$bundle/$name.app"
codesign --verify --deep --strict "$bundle/$name.app"
if [[ -e "$dest/$name.app" ]]; then
    old=$(mktemp -d "$BQT_CACHE/previous.XXXXXXXX")
    mv "$dest/$name.app" "$old/"
fi
mv "$bundle/$name.app" "$dest/"
rmdir "$bundle"
echo "Built $dest/$name.app"
