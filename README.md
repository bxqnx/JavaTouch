# Java-like Touch for LeviLauncher

This repository builds an ARM64 native LeviLauncher mod package (`.levipack`).

## What it currently does
- Adds a separate **Java-like Touch** toggle in LeviLauncher's native mod menu.
- When enabled, observes single-pointer touch movement and forwards the raw movement delta to LeviLauncher's existing `PojavControlsMod.nativeSendLookDelta(float, float)` bridge.
- Adds no smoothing, acceleration, or post-release inertia in this mod.
- Does not consume the touch event, so the launcher's normal touch handling remains active.

## Build from an Android phone
1. Upload all files from this project to your empty GitHub repository, keeping the folders.
2. Open the repository's **Actions** tab.
3. Select **Build JavaTouch levipack**.
4. Tap **Run workflow** and confirm.
5. When the run finishes successfully, open it and download the **JavaTouch-levipack** artifact.
6. Extract the downloaded artifact ZIP; inside is `JavaTouch.levipack`.

## Important testing note
This is an initial implementation based on the public LeviLauncher/preloader APIs and the source archive supplied for LeviLauncher Android 1.7.1. The JNI bridge is verified in that source as a public static native method. Actual touch scaling and whether the mod-menu toggle is exposed by the installed launcher build still require on-device testing. If the camera moves too fast/slow or the toggle does not appear, send the Actions build log and a screenshot; do not assume the first build is a final tested release.

Target ABI: `arm64-v8a`.
