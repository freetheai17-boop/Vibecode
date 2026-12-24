# Nanogram

Nanogram is a calm messenger for Android 12 and newer. The phone app talks to the Nanogram API. Locally that API is the Rust server, which also serves the download site. Grok Build hosting runs the Node API in `server/`, which uses the same routes and database schema.

Messages travel over HTTPS and are stored readable on the server. Nanogram does not use end-to-end encryption.

## Run locally

1. Start Postgres and create `nanogram` / `nanogram`.
2. Start the server:

```
cd rust-server
DATABASE_URL=postgres://nanogram:nanogram@127.0.0.1:5432/nanogram \
PORT=8080 WEB_DIR=../web ADMIN_PASSWORD=dev-admin \
cargo run
```

3. Open `http://127.0.0.1:8080/` for the download site.
4. Build the Android app:

```
cd android
./gradlew :app:assembleDebug
```

The debug build uses `http://10.0.2.2:8080`. Override with `-Pnanogram.baseUrl=https://your-host`.

On Android 17 the emulator treats `10.0.2.2` as the local network. The debug app asks for nearby-devices access. A script can grant it:

```
adb shell pm grant app.nanogram.messenger.debug android.permission.ACCESS_LOCAL_NETWORK
```

## Checks

```
./verify.sh
```

## Deploy

The Rust server listens on `PORT`, reads `DATABASE_URL`, and serves `WEB_DIR`. `DATABASE_URL` is required. Admin pages stay closed until `ADMIN_PASSWORD` is set. Optional: `INVITE_CODE`.

A multi-stage image is in `rust-server/Dockerfile`.

Grok Build hosting publishes the `server` folder as a Node app:

```
cd server
npm install
npm run build
PORT=8082 npm start
```

That process reads `DATABASE_URL` when it is set. Without it, local runs use PGlite.

## Release

Generate a keystore outside the repository, sign the release APK, put version, size and SHA-256 on the download page, and publish the server and site together.

## Backup

Back up Postgres. Media lives in `media_chunks`. Losing the signing key means installed apps cannot update.
