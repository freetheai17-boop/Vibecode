# Decisions

## Versions (pinned 2026-12-25)

- Android Gradle Plugin 9.5.3, Gradle 9.9.4, JDK 21, Kotlin 2.5.0, KSP 2.3.16
- compileSdk 37.2, targetSdk 37, minSdk 31
- Compose BOM 2026.12.00, Material 3 1.5.0, Navigation 3 1.2.2
- Hilt 2.61 with `kotlin-metadata-jvm` 2.5.0 on the processor path (Hilt 2.61 otherwise rejects Kotlin 2.5 metadata)
- Room 2.8.5, OkHttp 5.5.1, Coil 3.7.0, Media3 1.11.2
- Rust 1.101.0, axum 0.8, sqlx 0.9, prost 0.14

## Stack notes

- AGP 9 has built-in Kotlin, so modules do not apply `org.jetbrains.kotlin.android`.
- Android talks Protocol Buffers with a small encoder/decoder that follows `contract/nanogram.proto`. Wire remains the planned generator.
- sqlx uses runtime queries so the server builds without a live database at compile time.
- Default debug API URL is `http://10.0.2.2:8080` for the emulator.
- Android 17 (targetSdk 37) blocks that address until the runtime permission `ACCESS_LOCAL_NETWORK` is granted. The debug manifest declares it. Official guidance: https://developer.android.com/privacy-and-security/local-network-permission (checked 2026-12-25).

## Design

- Mockups in `design/DESIGN.html` set layout. Compose screens follow those structures: welcome mark, chat rows at 76 dp, bubbles, settings segmented lists, download site phone frames.
- Missing screens reuse the nearest mockup: sign-in reuses registration fields; devices reuse the privacy list.

## Hosting

- Phase 0 publish of the Rust server is still unverified. Grok Build Apps documentation describes web apps and Postgres, not a custom Rust process. If publish cannot run the binary, the choices are: host the Rust server elsewhere and publish only the site, or switch to Go with approval.

## Push

- Firebase is not configured. The app uses the live channel while open and a 15-minute WorkManager sync. Settings say notifications may be delayed.
