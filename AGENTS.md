# Nanogram

Read `PLAN.md` and `PROGRESS.md` at the start of every session.

- Android client: `android/`
- Rust server: `rust-server/`
- Hosted Node API and download site: `server/`
- Download site: `web/`
- Contract: `contract/nanogram.proto`

Do not redesign away from the mockups. Do not claim end-to-end encryption. Messages are HTTPS in transit and stored readable on the server.

Run `./verify.sh` before reporting a phase complete. Never report something as working unless it was run.

## Cursor Cloud specific instructions

- Nested virtualization is required for the emulator. Check with `emulator -accel-check`.
- Boot with `emulator -avd pixel_api37 -no-window -gpu swiftshader_indirect`.
- Local Postgres: `postgres://nanogram:nanogram@127.0.0.1:5432/nanogram`.
- Debug app talks to `http://10.0.2.2:8080`.
- Android 17 blocks that host address until `ACCESS_LOCAL_NETWORK` is granted. The debug manifest declares it, and the activity asks at launch. For scripts: `adb shell pm grant app.nanogram.messenger.debug android.permission.ACCESS_LOCAL_NETWORK`.
