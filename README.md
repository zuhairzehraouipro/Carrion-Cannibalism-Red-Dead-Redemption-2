# Carrion — Red Dead Redemption 2

**Carrion 5.0 beta 1** is a story-mode cannibalism mod for Red Dead Redemption 2. Meals have consequences: the mod tracks effects on the character's mind and body, and on how other people perceive them.

## Download and install

The ZIP currently provided for this project is the **source-code archive**, not a playable mod. The complete player-ready ZIP has not been uploaded or published yet. Check [Releases](https://github.com/zuhairzehraouipro/Carrion-Cannibalism-Red-Dead-Redemption-2/releases) for the playable package when it is available.

When installing the full release:

1. Install compatible versions of ScriptHookRDR2 and Lenny's Mod Loader (LML). The Carrion bridge is built against ScriptHookRDRNetAPI 2.2.
2. Back up your saves, then extract the **full playable release ZIP** into the Red Dead Redemption 2 game folder, preserving its folder structure.
3. Confirm the archive's `Guide.txt` and follow any release-specific setup steps. The package should place `Cannibalism.asi` and `Cannibalism.ini` beside the game executable, `CarrionBridge.dll` in `scripts`, and the mod content in `lml/Cannibalism`.
4. Launch Story Mode to play. This is not an online-mode mod.

Do not install the source-code ZIP into the game folder; it does not contain the game-ready binaries or the full audio and LML content.

## Source and building

The source is in [`src/`](src/), with additional build notes in [`src/BUILD.md`](src/BUILD.md). It contains the ASI and optional bridge source, story tables, tests, and offline voice-production tools. It does not contain the complete playable package.

Building is intended for Windows x64 and requires Visual Studio 2022 C++ tools and the Windows SDK. Rebuilding the C# bridge also requires ScriptHookRDRNetAPI 2.2. Python 3.11+ is needed for packaging and regenerating story tables. See `src/BUILD.md` for the full build process; a complete staged game-content tree is needed to package the playable release.
