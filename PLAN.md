Nanogram: Android messenger development plan

For Grok 4.7 (Extra High) in a Grok Build cloud agent on Ubuntu. Environment facts checked December 24, 2026.

0. How to start

1. Export this doc as Markdown and add it to the repository root as PLAN.md.
2. Start a cloud agent (not a local one), pick Grok 4.7 with Extra High effort, and give it Ubuntu.
3. On the environment page, turn on Nested virtualization so the Android emulator can run. If the option is missing, ask Grok Build support for access.
4. Attach images of the mockups, then paste this kickoff prompt:

Read PLAN.md completely. Build an app from it: the Android client in Kotlin, the backend in Rust, and a download site, with the backend and site published as a Grok Build app. The mockups in design/ and section 8 are the design; do not redesign. Do all setup yourself as section 2 describes: Google account, Firebase, every key, app signing, secrets and publishing. Call me only to sign in to Grok once, for phone checks, CAPTCHAs, terms or anything that costs money. Follow the phases in order and meet each exit gate. Keep PROGRESS.md current. Never report something as working unless you ran it. Do not switch language or stack without asking me.

Run one phase per session if usage cost matters. PROGRESS.md lets a fresh agent resume.

1. What the platform can and cannot do

- Grok Build Apps hosts web apps and provisions Postgres. It does not run an Android app at a URL. The public URL serves the API the phone talks to and a page that offers the APK.
- Publishing goes through the publish tray; the agent operates it from the human’s signed-in session. Security checks run first and block secrets or credential files.
- Visibility must be Public, because the phone cannot pass Grok Build sign-in. Individual plans can do this. On Teams or Enterprise an admin has to allow it. Never embed a Grok Build API key in the APK.
- Apps needs a paid plan with cloud agents.
- WebSocket support, request size limits and static file limits of the hosting are not confirmed. Whether it runs a Rust server is also unconfirmed. Phase 0 tests all of this before anything depends on it.

2. What the human provides

| When | All the human does |
| Start | Paste the kickoff prompt |
| Once | Sign in to Grok in the agent’s browser through the remote desktop |
| Phase 0 | Verify the phone number and say yes to Google’s terms |
| Only if shown | Solve a CAPTCHA |
| Phase 9 | Download the signing backup and install the APK |

If an optional item is missing, the agent builds the fallback and says so.

Firebase: the agent does the setup

The agent creates one Google account for this project in its own browser and then sets up Firebase there. It uses the human’s real details, asks for any it lacks, and asks before accepting terms. The human has accepted that Google may block or lock the account.

1. Open Chrome with computer use and register the account: a new Gmail address, or the Grok email through “use my current email”. Generate a strong password and hand it to the human privately, never in the repository or logs.
2. At phone verification, stop. Send the link or a screenshot of the QR code, or let the human take over the remote desktop to enter the number and code.
3. Install the Firebase and Google Cloud CLIs and sign both in using the same browser.
4. Create the project and the Android app app.nanogram.messenger, then fetch google-services.json.
5. Enable the FCM API. Create a service account limited to sending messages (roles/firebasecloudmessaging.admin) and one key, stored outside the repository.
6. Add that key to the app’s Secrets in the Apps dashboard, then delete the local copy.
7. Send a test push, then sign out.

If Google shows a CAPTCHA, hand it to the human. If it refuses the signup or locks the account, do not retry with more accounts: ask the human to sign in with an existing one, or ship the no-push fallback.

Everything else: also the agent

After the one Grok sign-in, do these with computer use and command-line tools:

- Environment: turn on nested virtualization, run a Build, and continue in a new agent if KVM needs it.
- Signing: generate the release keystore with random passwords, store it and the passwords as cloud agent secrets, register its SHA-1 and SHA-256 in Firebase, sign the APK and check it with apksigner verify. Give the human one private backup file.
- Keys: generate the server token secret, invite code and admin password, and add them with the Firebase key as app secrets.
- Publishing: choose the URL, press Publish, set Public, fix whatever the security checks report, then build the APK against that URL and publish again.

Never buy anything, change a plan or billing, or put keys in Git, logs or chat. If a dashboard step cannot be automated, give the human the exact taps.

3. Product

Nanogram is a fast, calm messenger inspired by how Telegram organizes chats. It must not use Telegram’s name, logo, icons, stickers, wallpapers or copy.

In version 1

- Sign up and sign in with username and password (no paid SMS)
- Profiles, username search, contacts, block and report
- Direct chats, groups up to 200 members, broadcast channels up to 1,000 subscribers
- Text, photos, files, voice messages
- Reply, edit, delete for me or everyone, forward, reactions, pinned messages
- Sent and read states, typing indicator, last seen with privacy control
- Saved Messages, drafts, archive, mute, chat folders (All, Unread, Groups, custom)
- Search across chats and messages
- Full offline reading and a send queue
- Notifications with inline reply
- Account deletion and a list of active sessions

Not in version 1

Voice and video calls (they need a TURN server the hosting does not provide), end-to-end encrypted chats, bots, stories, payments, sticker store, iOS, web client. Do not show buttons or menu items for any of these.

Messages are encrypted in transit and stored readable on the server. The privacy page and in-app text must say so and must never claim end-to-end encryption.

4. Rules for the agent

1. Read this file and PROGRESS.md at the start of every session.
2. Look up current official documentation before using any library API. Do not rely on memory for Compose, Material 3 or Grok Build.
3. Resolve the latest stable versions once, pin them in gradle/libs.versions.toml and Cargo.lock, and record them in docs/decisions.md.
4. Work in vertical slices: schema, API, repository, screen, test.
5. No TODO stubs, mock data in release builds, dead controls or commented-out code.
6. Commit after each verified slice with a plain, specific message.
7. After each phase, run all checks and attach screenshots or a screen recording.
8. When a check cannot run, write “unverified” and the reason. Never weaken or delete a test to make it pass.
9. When blocked twice on the same problem, write down what was tried and change approach.

5. Stack

Android

- Kotlin, Jetpack Compose 1.13 line, material3 1.5.0 or newer stable (Expressive APIs are stable from 1.5.0)
- material3-adaptive, Navigation 3, Hilt, Coroutines and Flow
- Room, Paging 3, DataStore, WorkManager
- OkHttp with Wire (Protocol Buffers)
- Coil 3 for images, Media3 for audio playback, system Photo Picker
- minSdk 31 (Android 12, so Material You always works), compile and target the latest stable API (37 at time of writing)
- JDK 21, Gradle with a version catalog, R8 full mode

Server

- Rust (latest stable): axum and tokio, a native binary with no virtual machine or garbage collector
- Postgres through sqlx with compile-time checked queries and checked-in migrations
- prost for Protocol Buffers, tower-http for zstd, Brotli and gzip
- argon2id password hashing, tracing for logs, cargo test and Clippy
- A plain HTTP server that listens on PORT, with a multi-stage Dockerfile, so it can run on any host
- Go is the only fallback, and only with the human’s approval. No Java, no Node backend, no .NET without native AOT

6. Repository layout

PLAN.md  PROGRESS.md  AGENTS.md
.cursor/environment.json
contract/nanogram.proto
server/            Rust: src/  migrations/  tests/  Dockerfile
web/               download site, static files served by server
design/            tokens, mockup exports
android/
  app/
  core/{model,data,database,network,designsystem,testing}
  feature/{auth,chatlist,chat,compose,profile,search,settings}
docs/              decisions, design notes, test reports

Only server/ and web/ are published.

Starting .cursor/environment.json:

{
  "virtualization": "nested",
  "baseInstall": "bash .cursor/install-toolchains.sh",
  "install": "cd server && cargo fetch"
}

The agent writes an idempotent install script for the SDK, platform tools, emulator and one system image. It checks the emulator with emulator -accel-check and boots it with -no-window -gpu swiftshader_indirect.

Without KVM, continue with Robolectric and Roborazzi screenshots, and mark every on-device behavior unverified.

7. Architecture

Android

One activity, unidirectional data flow. Each screen has a ViewModel exposing one immutable state object.

Room is the only source of truth for the UI. Network responses write to Room, and screens observe Room.

Outbox: a sent message is written locally with a clientMsgId and state pending, shown at once, then sent by a queue that survives process death (WorkManager). States are pending, sent, read, failed. Failed messages offer Retry and Delete.

Sync and realtime

This is the most important design decision, because it works on any hosting.

- Every change (message, edit, delete, reaction, read marker, membership) adds a row to updates for each affected user, numbered by that user’s own counter pts.
- Increment the counter in the same transaction, locking user rows in ID order. This keeps numbers gap-free and avoids deadlocks.
- The client calls GET /v1/sync?after=<pts> and applies results in order inside one Room transaction.
- The live channel only says “there is something new”. Try WebSocket first, then Server-Sent Events, then long polling. All three sit behind one LiveChannel interface.
- A lost or duplicated signal is harmless, because sync is idempotent.
- If the server runs as several instances, never keep connection or typing state only in memory. Use Postgres (notify, or short-lived rows).

Data model

| Table | Key fields |
| users | id, username (unique), display_name, bio, password_hash, pts, last_seen_at |
| sessions | id, user_id, refresh_hash, device_name, expires_at, push_token |
| chats | id, type (direct, group, channel, saved), title, photo_id, last_seq |
| members | chat_id, user_id, role, last_read_seq, muted_until, archived, pinned |
| messages | id, chat_id, seq, sender_id, client_msg_id, type, text, reply_to, forwarded_from, edited_at, deleted_at |
| reactions | message_id, user_id, emoji |
| media | id, owner_id, mime, size, sha256, width, height, duration_ms, placeholder |
| media_chunks | media_id, index, bytes |
| updates | user_id, pts, type, payload, created_at |
| blocks, reports, hidden_messages, folders | as named |

Constraints: unique (chat_id, seq) and unique (sender_id, client_msg_id). A direct chat is unique per user pair.

API

Write contract/nanogram.proto first and generate both the Rust and Kotlin types from it. Bodies are Protocol Buffers over HTTPS, which is smaller and faster to parse than JSON. All routes are under /v1:

- auth: register, login, refresh, logout, sessions
- users: me, search, profile, block, report, delete account
- chats: create, list, update, members, pin, archive, mute, read
- messages: page by before_seq, send, edit, delete, forward, react
- media: begin, upload chunk, finish, download with range support
- sync, live, search, typing, health

Errors use one shape with a stable code. The app maps codes to human sentences and never shows raw server text.

Media

- Without S3 keys, store 512 KB chunks in Postgres, with a 10 MB file cap and 200 MB per user. With keys, use object storage behind the same interface.
- Resize photos on the device to at most 1280 px WebP (originals only through “Send as file”) and strip location metadata before upload.
- Voice messages are AAC in M4A, with a waveform computed at recording time.
- Uploads resume, show progress and can be cancelled.

Push

With Firebase: data-only messages that wake the app to run sync, then post the notification. Without it: live channel while open and a periodic WorkManager sync (15 minutes at minimum). Settings must tell the user that notifications may be delayed.

Security

The server is public, so treat every request as hostile.

- Short-lived access tokens and rotating refresh tokens, stored hashed. On the device, encrypt them with an Android Keystore key.
- Check chat membership on every message, media and update read. Write tests that try to read another user’s data.
- Rate limit sign-up, sign-in, search, send and upload, with counters in Postgres.
- Offer an optional invite code for registration so a public URL is not an open sign-up.
- Never log message text, passwords or tokens.
- HTTPS only. Exclude tokens and the database from cloud backup.

Rust server performance

- Fully async, no blocking calls on the runtime; run argon2 on a blocking pool.
- One query per request where possible, indexes for every list and sync path, keyset pagination, never OFFSET.
- Batch fan-out inserts into updates. Keep the connection pool small and use a pooler if the database offers one.
- Stream media up and down; never hold a whole file in memory.
- Release profile: lto = "fat", codegen-units = 1, strip = true.

Targets at p95, measured on the server with a load test: send under 30 ms, sync under 20 ms, idle memory under 100 MB, cold start under 500 ms.

Traffic, caching and battery

The rule, borrowed from how Telegram feels: never download the same thing twice, and never make the user wait for something already on the device.

Show the cache first. The app opens on Room data with no network. Sync then fetches only changes after the last pts. History pages load 50 at a time, only when scrolled to, and are kept.

Send less. Protobuf bodies, zstd above 1 KB (Brotli or gzip as fallback), no recompression of media, one reused HTTP/2 connection. Read receipts are batched for 1 second. Typing signals go at most once every 5 seconds.

Images in three steps. A blurred placeholder of at most 200 bytes travels inside the message. A 320 px thumbnail loads when visible. The full image loads on tap or by the auto-download rules.

Cache media forever. A media ID never changes, so send Cache-Control: immutable. Forwarding reuses the ID without uploading again. Uploading your own file a second time is skipped by SHA-256 match. Downloads and uploads resume with ranges.

User controls, like Telegram:

| Setting | Options | Default |
| Auto-download on mobile data | Photos, voice, files by size | Photos and voice |
| Auto-download on Wi-Fi | Photos, voice, files by size | All up to 10 MB |
| Auto-download while roaming | Off, voice only | Off |
| Data saver | On, off; no prefetch, smaller uploads | Off |
| Keep media | 3 days, 1 week, 1 month, forever | 1 month |
| Maximum cache | 500 MB, 2 GB, 5 GB, no limit | 2 GB |

Storage settings show cache size per chat and type, with Clear. A data usage screen counts sent and received bytes by type and network. Evicting media never deletes message text.

Battery. No background polling when push works. Prefetch only on unmetered networks. Close the live channel shortly after the app leaves the screen.

Budgets, measured as application bytes: an empty sync under 300 bytes, a text send under 1 KB, reopening a cached chat downloads no messages again. Cached chat list visible within 800 ms of a cold start on a mid-range phone.

8. Design: Material 3 Expressive and Material You

Theme

- Root: MaterialExpressiveTheme with MotionScheme.expressive().
- Default: dynamic light and dark color from the wallpaper (dynamicLightColorScheme, dynamicDarkColorScheme), updating when the wallpaper changes. With “Wallpaper colors” off: the brand scheme below. No gradients.
- Settings: System, Light, Dark, a “Wallpaper colors” switch, and pure black.
- Use color roles only. No hex values in feature code.
- Type: Roboto Flex, bundled (Latin and Cyrillic subsets), as specified in the type scale below.
- Spacing: 4 dp grid, with tokens. Shapes: from the theme scale.

Where to be expressive

Expression marks important moments. Reading a conversation stays quiet.

| Element | Component or behavior |
| New chat, group, channel | FAB menu |
| Attachment choices | Connected button group in a bottom sheet |
| Send and record | One button that morphs between microphone and send |
| Selected messages | Floating toolbar |
| Settings and profile | Segmented list items |
| Loading | Shape-morphing loading indicator |
| Upload and voice playback | Wavy progress indicator |
| Folder filters | Toggle chips with shape morph |
| Message bubbles | Corner radius changes by position in a group |
| Reactions | Short spring pop with light haptic |

Screens

1. Welcome, sign up, sign in
2. Chat list with folders, search, archive and connection status in the top bar
3. Chat: date headers, unread divider, jump to newest, swipe to reply, long-press actions
4. Composer: multi-line, drafts, reply and edit previews, voice recording with cancel and lock
5. Media viewer with zoom and shared-element transition
6. New chat, new group, new channel
7. Profile, group or channel info, member management, shared media
8. Search with chats and messages sections
9. Settings: account, privacy, notifications, appearance, storage, sessions, about, open source licenses

Every screen needs designed loading, empty, error and offline states.

Material You beyond color

- Themed adaptive icon with a monochrome layer, and a matching splash screen
- Edge to edge, predictive back, correct keyboard insets
- Conversation notifications, MessagingStyle, inline reply, dynamic shortcuts, share target
- Per-app language support, with all text in resources
- List and detail panes on tablets and foldables; survive rotation and resizing

Accessibility

- TalkBack labels and custom actions for every gesture (swipe to reply must also be a menu item)
- 48 dp touch targets, 200% font scale, right-to-left layouts
- Contrast checked in brand and dynamic themes
- Reduced motion replaces springs and morphs with fades

Design principles

1. Content first: names and messages are the loudest things on screen.
2. One primary action per screen.
3. Flat by default. Separate with surface tone and space, not shadows or borders.
4. Thumb reach: main actions sit in the lower half.
5. Every state is designed: loading, empty, error, offline, long text, large font.

Brand color scheme

Used when wallpaper colors are off, and on the download site. Seed #006A60.

| Role | Light | Dark |
| primary | #006A60 | #82D5C8 |
| onPrimary | #FFFFFF | #003731 |
| primaryContainer | #9EF2E4 | #005048 |
| onPrimaryContainer | #00201C | #9EF2E4 |
| secondaryContainer | #CCE8E2 | #334B47 |
| surface | #F4FBF8 | #0E1513 |
| surfaceContainer | #E9EFED | #1A211F |
| surfaceContainerHigh | #E3EAE7 | #252B2A |
| onSurface | #161D1B | #DDE4E1 |
| onSurfaceVariant | #3F4946 | #BEC9C5 |
| outlineVariant | #BEC9C5 | #3F4946 |
| error | #BA1A1A | #FFB4AB |

Role mapping: screen is surface; outgoing bubble primaryContainer; incoming bubble surfaceContainerHigh; composer surfaceContainer; unread badge primary (muted chats outlineVariant); links primary. Avatar fallbacks cycle through the primary, secondary and tertiary containers by user ID.

Type scale

| Style | Size / line (sp) | Weight | Used for |
| headlineMedium emphasized | 28 / 36 | 600 | Screen titles when expanded |
| titleLarge | 22 / 28 | 500 | Collapsed top bar |
| titleMedium | 16 / 24 | 500 | Chat name (700 if unread) |
| titleSmall | 14 / 20 | 600 | Sender name in groups, section headers |
| bodyLarge | 16 / 24 | 400 | Message text, inputs |
| bodyMedium | 14 / 20 | 400 | Chat preview, descriptions |
| labelLarge | 14 / 20 | 500 | Buttons, chips |
| labelSmall | 11 / 16 | 500 | Message time, badges |

Message text size is adjustable from 14 to 22 sp on top of the system font scale. Times use tabular figures. Never set sizes outside the theme.

Shape, space and motion

- Corners (dp): 4, 8, 12, 16, 20, 28, 32, full. Bubbles 20, dropping to 6 on the joined side inside a group. Sheets 28. Composer and search full.
- Spacing (dp): 4, 8, 12, 16, 24, 32. Screen margin 16. Bubble padding 12 by 8. Gap 2 within a group, 8 between groups.
- Elevation: level 0 everywhere except FAB, menus and the floating toolbar.
- Motion: take specs from MaterialTheme.motionScheme (spatial for movement and size, effects for color and fade). No hand-written durations. Lists never animate on first load.

Component sizes

| Component | Specification |
| Chat row | 76 dp high, 56 dp avatar, two text lines, time and badge on the right |
| Bubble | Max 80% of width (480 dp on tablets), time inside the last line |
| Composer | Min 56 dp, grows to 6 lines, 48 dp morphing send button |
| Top bar | Flexible medium on lists, small with avatar and status in chat |
| Folder chips | Single scrolling row, 40 dp high |

Screen drafts

Chat list:

 Nanogram                    [search]
 [All] [Unread 3] [Groups] [Work]
 (AV) Anna Sokolova            14:32
      See you at seven          (2)
 (AV) Design team              13:05
      Ilya: new mockups
 (AV) Saved Messages             Tue
                              [ + ]

Chat:

 [<] (AV) Anna Sokolova         [...]
          online
             - Today -
  | Are we still on for tonight? |
        | Yes, at seven      14:31 vv |
  | See you then 14:32 |
 [+] [ Message              ] [mic]

Settings:

 [<] Settings
      (AVATAR)  Name  @username
  Account
  Privacy and security
  Notifications
  Appearance   (theme, wallpaper colors)
  Data and storage
  Devices
  Language     (English, Russian)

App icon and graphics

An original mark: a rounded speech shape with one small dot, flat, on the brand color. Provide adaptive foreground, background and monochrome layers. No paper plane. Empty states reuse the same two shapes.

Languages

English and Russian from the first build, with correct plural forms. Check every screen in Russian, where strings run longer.

Download site

Static HTML and CSS in web/, served by the Rust server. It uses the brand scheme and type scale, follows the system light or dark setting, works without JavaScript and loads under 150 KB including screenshots. No trackers or third-party requests. A website cannot read the phone wallpaper, so it keeps the brand colors.

 [icon] Nanogram                 RU | EN

 A calm, fast messenger
 Light on mobile data. Android 12+.

 [  Download APK  ]
 version · size · date · SHA-256

 [screenshot] [screenshot] [screenshot]

 How to install
 1. Download   2. Allow from this source
 3. Open and sign up

 Privacy in brief  ·  What’s new

Pages: /, /privacy, /changelog. Russian copies live under /ru. On a desktop, show a QR code that opens the page on a phone.

Design source of truth

The exported mockups in design/ fix layout, positions and hierarchy. Build them in Compose with real Material 3 components, not as copied HTML. Do not invent a different layout. If a screen is missing, reuse the nearest one’s structure and note it in docs/decisions.md.

9. Making it feel made by people

These are acceptance criteria, checked in Phase 8.

Writing. Short, plain sentences in sentence case. Say what happened and what to do: “Couldn’t send. Tap to retry.” No “Oops”, exclamation marks, emoji in interface text, or slogans.

Visuals. One icon family (Material Symbols Rounded). No gradient blobs, glass effects, decorative cards around every row, or stock illustrations. Draw at most a few simple empty-state graphics that share one style.

Behavior. Scroll position is kept. New messages do not yank a user who is reading history. Drafts survive process death. Buttons respond at once. The keyboard never covers the composer.

Details. Smart timestamps (time, weekday, date), grouped messages, emoji-only messages shown larger, correct plurals, tappable links, copy confirmation only where the system gives none.

Test data. Seed believable people and conversations for development with different lengths, languages and long names. No lorem ipsum, no “Test User 1”. Release builds start empty.

Code. Clear names, small files, comments that explain why. A README written for a new developer.

After each UI phase, review screenshots and write at least five specific flaws, then fix them.

10. Phases and exit gates

Phase 0: Prove the ground

- Set up the environment, build an empty Compose app, boot the emulator.
- Publish a tiny Rust server (press Publish from the signed-in browser). If Grok Build Apps cannot run it, stop and offer two choices: host the Rust server elsewhere and publish only the site here, or try Go. From outside, test database writes, WebSocket, SSE, a 25-second request, a 1 MB upload, and a 25 MB static download.
- Record results in docs/decisions.md and choose the live transport and APK hosting.

Gate: the emulator or a written fallback works, and a public health URL answers.

Phase 1: Design system

Theme, tokens, shared components and a debug-only gallery screen.

Gate: screenshots in light, dark, two dynamic palettes, Russian and 200% font match section 8 and the mockups.

Phase 2: Server core

Contract, migrations, auth, chats, messages, updates and sync.

Gate: integration tests against real Postgres cover permissions, duplicate sends and 50 concurrent sends without gaps.

Phase 3: Android core

Auth, chat list, chat, Room, outbox, paging.

Gate: emulator and a scripted second user exchange messages. Airplane mode, send, kill the app, reconnect: the message arrives exactly once.

Phase 4: Live behavior

Live channel, read states, typing, last seen, reconnect with backoff.

Gate: with the app open, messages appear within 2 seconds on a good connection, and nothing is lost after 100 messages with forced disconnects.

Phase 5: Media

Photos, files, voice, viewer, cache controls.

Gate: interrupted uploads resume and checksums match.

Phase 6: Full messaging

Groups, channels, roles, reply, edit, delete, forward, reactions, pins, folders, archive, search.

Gate: a permission test for every role and action.

Phase 7: Notifications, settings, safety

Push or fallback, inline reply, privacy settings, block, report, sessions, account deletion. Reports go to a protected admin page.

Gate: each setting changes real behavior and persists.

Phase 8: Polish

Motion, adaptive layouts, accessibility, section 9 review, R8, baseline profile.

Gate: no crash in a 20-minute scripted and random-input run; long chat scrolls without visible stalls; the server and traffic budgets in section 7 are measured and met or explained; checklist passes.

Phase 9: Release

1. Publish the final server and get its URL.
2. Build a signed release APK with that URL as BASE_URL. Keep the keystore out of the repository; losing it means installed apps cannot be updated.
3. Add the APK to the download page with version, size, SHA-256, install steps and privacy page. If the file is too large for the hosting, link a GitHub Release.
4. The agent republishes; the human installs on a real phone.

Gate: a clean phone downloads, installs, registers and chats with a second account through the public URL.

Android developer verification already affects sideloaded apps in Brazil, Indonesia, Singapore and Thailand and is due to expand worldwide in 2027. Register the package name and signing key before sharing the APK widely.

11. Testing

| Layer | Tool |
| Kotlin logic | JUnit, coroutine test, Turbine |
| Database and migrations | Room testing |
| Screens | Compose UI tests, Roborazzi screenshots |
| End to end | Emulator, plus a script acting as other users |
| Server | cargo test with real Postgres, plus a load test |
| Contract | Protobuf round-trip tests between Kotlin and Rust |
| Static checks | Android Lint, ktlint, detekt, rustfmt, Clippy |

Create one command, ./verify.sh, that runs everything and fails on any error.

12. Risks

| Risk | Response |
| No WebSocket on the hosting | SSE or long polling; sync design is unchanged |
| No emulator access | Screenshot and unit tests; human tests on phone; mark unverified |
| Database fills with media | Quotas, caps, S3 option, admin usage view |
| Publish check blocks a file | Remove the secret from files and use app secrets; never work around the check |
| Context lost between sessions | PROGRESS.md: done, next, open problems, commands |
| Scope grows | Anything outside section 3 goes to docs/later.md |

13. Done means

- [ ] All phase gates passed, or listed as unverified with reasons
- [ ] ./verify.sh passes from a fresh clone
- [ ] No dead controls or placeholder text
- [ ] Public URL serves the API, download page and privacy page
- [ ] Signed APK installs and works on a real phone
- [ ] README covers running, deploying, backing up and releasing
- [ ] Final report lists known limits honestly
