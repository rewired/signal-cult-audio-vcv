# Verification

The Windows workflow packages both modules, runs the Filter Cult model checks and compiles the Drift regression program. Run the latter locally with Rack on PATH. The SDK supplies an import library only. Use clang-format 19.1.7 with the repository configuration for files under `src/drift`. Run `node tests/migration.cjs` with Node 24 and Playwright to verify offline conversion of compressed patches and presets.

Run from the repository root in MSYS2 MinGW64 with RACK_DIR set to Rack SDK 2.6.6. Set RACK_HOME to the Rack Free 2.6.6 application directory. Use an isolated test directory with the freshly built SignalCultAudio folder, Inklen-CableColourKey, MindMeldModular, Stoermelder-P1, Fundamental, Valley, Atomic, VultModulesFree, SurgeXTRack and PUNOVintage under its plugins/ directory. The test host uses Rack developer mode.

```sh
mkdir -p build/profile/plugins
make dist
cp -r dist/SignalCultAudio build/profile/plugins/
export PATH="$RACK_HOME:$PATH"
compile_test() {
  g++ -D_USE_MATH_DEFINES -std=c++17 -O2 -I"$RACK_DIR/include" -I"$RACK_DIR/dep/include" -L"$RACK_DIR" "$@" -lRack
}
compile_test tests/relay.cpp -o build/mixdown.exe
build/mixdown.exe "$RACK_HOME" "$PWD/build/profile" "$PWD/examples/Drift - Velvet Relay.vcv" 20
compile_test tests/check.cpp -o build/check.exe
build/check.exe
compile_test -DDRIFT_UI_TEST tests/render.cpp -o build/ui.exe
build/ui.exe "$RACK_HOME" "$PWD/build/profile" "$PWD/tests/wired.vcv"
compile_test -DDRIFT_PATCH_TEST tests/render.cpp -o build/rackcheck.exe
build/rackcheck.exe "$RACK_HOME" "$PWD/build/profile" "$PWD"/examples/*.vcv "$PWD"/examples/filtercult/*.vcv "$PWD/tests/wired.vcv" "$PWD/docs/drift/lab-template.vcv"
```

The Velvet Relay probe writes 48 kHz stereo float samples to `build/relay.f32` and checks parameter mapping, chord reconnection and state restore. The legacy fixture exercises the 2.0.0.1 manifest and cable layout. The UI probe logs individual checks. The patch probe requires all modules and cables and checks save/reset/restore for every Drift instance. Run on a desktop with working OpenGL.

For the manual, install Node.js and Playwright with Chromium or set BROWSER_EXE to the browser executable. Run `make manual` then `node docs/check.cjs`. Set MANUAL_URL to the deployed Drift manual URL (drift/), including its trailing slash, to test the online edition. The online server must support byte ranges for FLAC seeking.

## Filter Cult and the combined plugin

Use the same Rack SDK, profile and RACK_HOME as above. Add MindMeld Modular to the test profile for PatchMaster in the two filter examples. Run from the repository root.

```sh
for test in check extended sum host; do
  compile_test -std=gnu++20 -fno-char8_t "tests/filtercult/$test.cpp" -o "build/fc-$test.exe" || exit 1
  "build/fc-$test.exe" "$RACK_HOME" "$PWD/build/profile" || exit 1
done
for patch in "$PWD"/examples/filtercult/*.vcv; do
  build/fc-host.exe "$RACK_HOME" "$PWD/build/profile" "$patch" || exit 1
done
node docs/filtercult/check.cjs
```

The host resolves both models from the SignalCultAudio plugin. For patch tests it replaces Audio 2 with a passive stereo tap, checks stopped startup, starts playback, checks both channels and the chord pitches, then exercises RST and stops playback. Hardware playback is outside this test.

Use `make site` to build both online manuals. The root lists both modules. Drift uses drift/ and Filter Cult uses filtercult/. Old root fragments redirect to Drift. The filter renderer needs a C++20 compiler. The offline checks use the HTML files from `make manual`.
