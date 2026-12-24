# Progress

Updated 2026-12-25.

## Done

- Design mockups unpacked from `design/DESIGN.html` without loading the 8 MB file.
- Contract: `contract/nanogram.proto`.
- Server: Rust/axum/sqlx/prost, migrations, auth, chats, messages, media, sync, live (WebSocket, SSE, long poll), search, folders, privacy, admin reports.
- Download site: `/`, `/privacy`, `/changelog` and Russian copies. Brand colors, no JavaScript. Size is under 150 KB.
- Android debug client: welcome, register, sign in, chat list, direct chat, composer, search, new chat, settings, appearance, privacy, storage, group info. English and Russian strings.
- Emulator (API 37, KVM): registered `anna_emu4`, opened a direct chat with `ilya_emu4`, sent a message, and received a reply while the chat stayed open.
- `./verify.sh` passed: API tests (4), rustfmt, clippy `-D warnings`, `assembleDebug`, site size.

## Next

- Install the signed APK on a real phone. Emulator registration against the public API worked.
- Put the signed APK, size, and SHA-256 on the download page. The page still points at `/nanogram.apk`.

## Open problems

- Android protobuf uses a hand-written codec that matches `nanogram.proto`. Wire generation is not wired yet.
- Server queries are runtime sqlx, not compile-time `query!`.
- Push uses the no-Firebase fallback: live poll while open, WorkManager every 15 minutes. Firebase needs a Google account and a phone check.
- Android 17 blocks `10.0.2.2` until `ACCESS_LOCAL_NETWORK` is granted. The debug build declares and requests it.
- Grok Build hosting runs a web app, not the Rust binary. The Rust crate lives in `rust-server/`. `server/` is the Node API and download site, using the same protobuf routes and Postgres schema.
- `https://nanogram.apps.grok.bot/health` returns the protobuf health response. The live site serves `/`, `/privacy`, and `/ru`.
- The published API registered two users, delivered a direct message, and stored a file. Those accounts, and the emulator account `phone_a_live1`, were deleted afterward and can no longer sign in.
- A signed release APK was built with `-Pnanogram.baseUrl=https://nanogram.apps.grok.bot`. `apksigner verify` passed. The emulator installed it and `phone_a_live1` reached Saved Messages. A real-phone install is unverified.
- Not every Phase 5–8 gate is measured: resumed uploads, 100-message disconnects, and the traffic budgets are unverified. The release build did run R8.

## Commands

```
# server
cd rust-server && DATABASE_URL=postgres://nanogram:nanogram@127.0.0.1:5432/nanogram PORT=8080 WEB_DIR=../web cargo run

# tests
./verify.sh

# android
cd android && ./gradlew :app:assembleDebug
adb shell pm grant app.nanogram.messenger.debug android.permission.ACCESS_LOCAL_NETWORK
```
