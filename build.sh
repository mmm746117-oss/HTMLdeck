#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
rm -rf build
mkdir -p build/Payload/HTMLDeck.app
APP=build/Payload/HTMLDeck.app
SDK=$(xcrun --sdk iphoneos --show-sdk-path)
SDKVER=$(xcrun --sdk iphoneos --show-sdk-version)
xcodebuild -version
xcrun --sdk iphoneos clang -isysroot "$SDK" -target arm64-apple-ios15.0 -Os -c LocalServer.c -o build/LocalServer.o
xcrun --sdk iphoneos clang -isysroot "$SDK" -target arm64-apple-ios15.0 -fobjc-arc -fblocks -Os main.m build/LocalServer.o -framework UIKit -framework Foundation -framework WebKit -framework UniformTypeIdentifiers -lz -Wl,-headerpad,0x4000 -o "$APP/HTMLDeck"
cp Resources/* "$APP/"
/usr/libexec/PlistBuddy -c "Add :DTSDKName string iphoneos$SDKVER" "$APP/Info.plist"
plutil -lint "$APP/Info.plist"
xcrun vtool -show-build "$APP/HTMLDeck"
codesign --force --sign - "$APP"
codesign --verify --strict --verbose=2 "$APP"
(cd build && zip -qr HTMLDeck-2.0.3.ipa Payload)
unzip -tq build/HTMLDeck-2.0.3.ipa
echo 'build/HTMLDeck-2.0.3.ipa'
