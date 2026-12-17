# Verification

Run from the repository root in MSYS2 MinGW64 with RACK_DIR set to Rack SDK 2.6.6. Set RACK_HOME to the Rack Free 2.6.6 application directory. Use an isolated test directory with the freshly built DriftLab folder, Fundamental, Valley, Atomic and VultModulesFree under its plugins/ directory. The test host uses Rack developer mode.

```sh
mkdir -p build/profile/plugins
make dist
cp -r dist/DriftLab build/profile/plugins/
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
build/rackcheck.exe "$RACK_HOME" "$PWD/build/profile" "$PWD"/examples/*.vcv "$PWD/tests/wired.vcv" "$PWD/docs/lab-template.vcv"
```

The Velvet Relay probe writes 48 kHz stereo float samples to `build/relay.f32` and checks parameter mapping, chord reconnection and state restore. The legacy fixture exercises the 2.0.0.1 manifest and cable layout. The UI probe logs individual checks. The patch probe requires all modules and cables and checks save/reset/restore for every Drift instance. Run on a desktop with working OpenGL.

For the manual, install Node.js and Playwright with Chromium or set BROWSER_EXE to the browser executable. Run `make manual` then `node docs/check.cjs`. Set MANUAL_URL to the deployed manual URL, including its trailing slash, to test the online edition. The online server must support byte ranges for FLAC seeking.
