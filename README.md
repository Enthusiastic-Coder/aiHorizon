# AIHorizon

Open `CMakeLists.txt` in Qt Creator and select a Qt 6.11 kit for Windows MSVC x64 or Android. Initialize the pinned dependencies before configuring a fresh checkout.

```sh
git submodule update --init --recursive
```

## Windows

From an x64 MSVC developer shell with CMake and Ninja on your PATH, replace `<Qt kit>` with the path to the Qt MSVC kit.

```powershell
cmake -S . -B build/windows -G "Ninja Multi-Config" -DCMAKE_PREFIX_PATH="<Qt kit>"
cmake --build build/windows --config Release
```

Run `build/windows/bin/Release/AIHorizon.exe`. The build deploys the Qt runtime, Assimp DLL, models, shaders, and resource packs beside the executable.

## Android

Set the release version in `android/AndroidManifest.xml`. Both builds use its `android:versionName` for the in-app version and What’s New notice. Android also uses `android:versionCode` to order updates.

Configure the Qt Creator Android kit with JDK 17, the Qt kit's Android NDK, and Android SDK Platform and Build Tools 36. The kit uses the same package ID and manifest version as before. Use Qt Creator's Android packaging options for an APK or a signed App Bundle. From an Android build configured with Ninja, the equivalent packaging targets are `apk` and `aab`.

CMake generates the `main`, `patch`, and `extra` install-time asset packs from their respective `.qrc` files. Use the App Bundle for Play Asset Delivery. The standalone APK includes the models and shaders in its base assets. The Android package template and generated assets are staged in the build directory.
