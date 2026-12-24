use std::convert::Infallible;
use std::time::Duration;

use axum::body::Bytes;
use axum::extract::ws::{Message as WsMessage, WebSocket, WebSocketUpgrade};
use axum::extract::{Path, Query, State};
use axum::http::{header, HeaderMap, StatusCode};
use axum::response::sse::{Event, KeepAlive, Sse};
use axum::response::{Html, IntoResponse, Response};
use chrono::{DateTime, Utc};
use futures::StreamExt;
use prost::Message;
use serde::Deserialize;
use tokio_stream::wrappers::BroadcastStream;
use uuid::Uuid;

use crate::auth::{
    access_expiry, hash_password, hash_token, random_token, refresh_expiry, require_member,
    verify_password, AuthUser,
};
use crate::codec::{decode, encode};
use crate::error::{ApiError, ApiResult};
use crate::pb;
use crate::state::{AppState, LiveEvent};

const CHUNK: i32 = 512 * 1024;
const MAX_FILE: i64 = 10 * 1024 * 1024;
const MAX_USER_BYTES: i64 = 200 * 1024 * 1024;

#[derive(sqlx::FromRow)]
struct UserRow {
    id: Uuid,
    username: String,
    display_name: String,
    bio: String,
    last_seen_at: DateTime<Utc>,
    last_seen_privacy: String,
}

fn user_pb(row: &UserRow, viewer: Option<Uuid>, online: bool) -> pb::User {
    let hide = row.last_seen_privacy == "nobody"
        || (row.last_seen_privacy == "contacts" && viewer != Some(row.id) && !online);
    pb::User {
        id: row.id.to_string(),
        username: row.username.clone(),
        display_name: row.display_name.clone(),
        bio: row.bio.clone(),
        last_seen_at: if hide {
            0
        } else {
            row.last_seen_at.timestamp_millis()
        },
        online: if hide { false } else { online },
        last_seen_privacy: row.last_seen_privacy.clone(),
    }
}

async fn load_user(state: &AppState, id: Uuid) -> ApiResult<UserRow> {
    sqlx::query_as::<_, UserRow>(
        "SELECT id, username, display_name, bio, last_seen_at, last_seen_privacy
         FROM users WHERE id = $1 AND deleted_at IS NULL",
    )
    .bind(id)
    .fetch_optional(&state.pool)
    .await?
    .ok_or_else(ApiError::not_found)
}

async fn rate_limit(state: &AppState, key: &str, max: i32, window_secs: i64) -> ApiResult<()> {
    let row = sqlx::query_as::<_, (DateTime<Utc>, i32)>(
        "INSERT INTO rate_limits(key, window_start, count) VALUES ($1, now(), 1)
         ON CONFLICT (key) DO UPDATE SET
           count = CASE WHEN rate_limits.window_start < now() - ($2 || ' seconds')::interval
                        THEN 1 ELSE rate_limits.count + 1 END,
           window_start = CASE WHEN rate_limits.window_start < now() - ($2 || ' seconds')::interval
                               THEN now() ELSE rate_limits.window_start END
         RETURNING window_start, count",
    )
    .bind(key)
    .bind(window_secs.to_string())
    .fetch_one(&state.pool)
    .await?;
    if row.1 > max {
        Err(ApiError::too_many())
    } else {
        Ok(())
    }
}

fn valid_username(name: &str) -> bool {
    let len = name.len();
    (3..=32).contains(&len) && name.chars().all(|c| c.is_ascii_alphanumeric() || c == '_')
}

async fn fanout(
    tx: &mut sqlx::Transaction<'_, sqlx::Postgres>,
    user_ids: &[Uuid],
    kind: &str,
    payload: Vec<u8>,
) -> ApiResult<()> {
    let mut ids = user_ids.to_vec();
    ids.sort();
    ids.dedup();
    for id in &ids {
        sqlx::query("SELECT id FROM users WHERE id = $1 FOR UPDATE")
            .bind(id)
            .execute(&mut **tx)
            .await?;
    }
    for id in ids {
        let pts: i64 =
            sqlx::query_scalar("UPDATE users SET pts = pts + 1 WHERE id = $1 RETURNING pts")
                .bind(id)
                .fetch_one(&mut **tx)
                .await?;
        sqlx::query("INSERT INTO updates(user_id, pts, type, payload) VALUES ($1, $2, $3, $4)")
            .bind(id)
            .bind(pts)
            .bind(kind)
            .bind(&payload)
            .execute(&mut **tx)
            .await?;
        sqlx::query(
            "INSERT INTO live_signals(user_id, kind, chat_id, from_user) VALUES ($1, 'sync', NULL, NULL)",
        )
        .bind(id)
        .execute(&mut **tx)
        .await?;
    }
    Ok(())
}

async fn chat_member_ids(state: &AppState, chat_id: Uuid) -> ApiResult<Vec<Uuid>> {
    Ok(
        sqlx::query_scalar::<_, Uuid>("SELECT user_id FROM members WHERE chat_id = $1")
            .bind(chat_id)
            .fetch_all(&state.pool)
            .await?,
    )
}

async fn require_owned_media(state: &AppState, user_id: Uuid, media_id: Uuid) -> ApiResult<()> {
    let owner: Option<Uuid> =
        sqlx::query_scalar("SELECT owner_id FROM media WHERE id=$1 AND finished")
            .bind(media_id)
            .fetch_optional(&state.pool)
            .await?;
    match owner {
        Some(owner) if owner == user_id => Ok(()),
        Some(_) => Err(ApiError::forbidden()),
        None => Err(ApiError::not_found()),
    }
}

async fn require_media_access(state: &AppState, user_id: Uuid, media_id: Uuid) -> ApiResult<()> {
    let allowed: Option<i32> = sqlx::query_scalar(
        "SELECT 1 FROM media md
         WHERE md.id=$1 AND md.finished AND (
           md.owner_id=$2 OR EXISTS (
             SELECT 1 FROM messages m JOIN members mb ON mb.chat_id=m.chat_id
             WHERE m.media_id=md.id AND mb.user_id=$2 AND m.deleted_at IS NULL
           )
         )",
    )
    .bind(media_id)
    .bind(user_id)
    .fetch_optional(&state.pool)
    .await?;
    if allowed.is_none() {
        return Err(ApiError::forbidden());
    }
    Ok(())
}

async fn notify(state: &AppState, user_ids: &[Uuid]) {
    for id in user_ids {
        let _ = state.live.send(LiveEvent {
            user_id: *id,
            kind: "sync".into(),
            chat_id: None,
            from_user: None,
        });
    }
}

async fn issue_session(
    state: &AppState,
    user: UserRow,
    device_name: &str,
) -> ApiResult<pb::AuthResponse> {
    let access = random_token();
    let refresh = random_token();
    let access_exp = access_expiry();
    let refresh_exp = refresh_expiry();
    let session_id: Uuid = sqlx::query_scalar(
        "INSERT INTO sessions(user_id, refresh_hash, access_hash, access_expires_at, device_name, expires_at)
         VALUES ($1,$2,$3,$4,$5,$6) RETURNING id",
    )
    .bind(user.id)
    .bind(hash_token(&refresh))
    .bind(hash_token(&access))
    .bind(access_exp)
    .bind(device_name)
    .bind(refresh_exp)
    .fetch_one(&state.pool)
    .await?;
    Ok(pb::AuthResponse {
        access_token: access,
        refresh_token: refresh,
        expires_at: access_exp.timestamp_millis(),
        user: Some(user_pb(&user, Some(user.id), true)),
        session: Some(pb::Session {
            id: session_id.to_string(),
            device_name: device_name.to_string(),
            created_at: Utc::now().timestamp_millis(),
            last_seen_at: Utc::now().timestamp_millis(),
            current: true,
        }),
    })
}

pub async fn health() -> impl IntoResponse {
    encode(pb::Health {
        status: "ok".into(),
        time: Utc::now().timestamp_millis(),
    })
}

pub async fn register(
    State(state): State<AppState>,
    headers: HeaderMap,
    body: Bytes,
) -> ApiResult<Response> {
    rate_limit(&state, &format!("reg:{}", client_ip(&headers)), 8, 3600).await?;
    let req: pb::RegisterRequest = decode(&body)?;
    if !valid_username(&req.username) {
        return Err(ApiError::bad(
            "bad_username",
            "Use 3 to 32 latin letters, digits or _.",
        ));
    }
    if req.display_name.trim().is_empty() || req.display_name.len() > 64 {
        return Err(ApiError::bad("bad_name", "Enter a name."));
    }
    if req.password.len() < 8 {
        return Err(ApiError::bad("bad_password", "Use at least 8 characters."));
    }
    if let Some(code) = &state.invite_code {
        if req.invite_code != *code {
            return Err(ApiError::forbidden());
        }
    }
    let hash = tokio::task::spawn_blocking({
        let password = req.password.clone();
        move || hash_password(&password)
    })
    .await
    .map_err(|e| ApiError::Any(e.into()))??;
    let mut tx = state.pool.begin().await?;
    let user_id: Uuid = sqlx::query_scalar(
        "INSERT INTO users(username, display_name, password_hash) VALUES ($1,$2,$3) RETURNING id",
    )
    .bind(req.username.trim().to_lowercase())
    .bind(req.display_name.trim())
    .bind(hash)
    .fetch_one(&mut *tx)
    .await
    .map_err(|e| match e {
        sqlx::Error::Database(db) if db.constraint() == Some("users_username_key") => {
            ApiError::conflict("username_taken", "That username is taken.")
        }
        other => other.into(),
    })?;
    let chat_id: Uuid = sqlx::query_scalar(
        "INSERT INTO chats(type, title, created_by) VALUES ('saved', 'Saved Messages', $1) RETURNING id",
    )
    .bind(user_id)
    .fetch_one(&mut *tx)
    .await?;
    sqlx::query("INSERT INTO members(chat_id, user_id, role) VALUES ($1,$2,'owner')")
        .bind(chat_id)
        .bind(user_id)
        .execute(&mut *tx)
        .await?;
    tx.commit().await?;
    let user = load_user(&state, user_id).await?;
    let device = if req.device_name.is_empty() {
        "Android"
    } else {
        req.device_name.as_str()
    };
    Ok(encode(issue_session(&state, user, device).await?))
}

pub async fn login(
    State(state): State<AppState>,
    headers: HeaderMap,
    body: Bytes,
) -> ApiResult<Response> {
    rate_limit(&state, &format!("login:{}", client_ip(&headers)), 12, 900).await?;
    let req: pb::LoginRequest = decode(&body)?;
    let row = sqlx::query_as::<_, (Uuid, String)>(
        "SELECT id, password_hash FROM users WHERE username = $1 AND deleted_at IS NULL",
    )
    .bind(req.username.trim().to_lowercase())
    .fetch_optional(&state.pool)
    .await?;
    let Some((id, hash)) = row else {
        return Err(ApiError::Msg(
            StatusCode::UNAUTHORIZED,
            "bad_credentials",
            "Wrong username or password.",
        ));
    };
    let ok = tokio::task::spawn_blocking({
        let password = req.password.clone();
        move || verify_password(&password, &hash)
    })
    .await
    .unwrap_or(false);
    if !ok {
        return Err(ApiError::Msg(
            StatusCode::UNAUTHORIZED,
            "bad_credentials",
            "Wrong username or password.",
        ));
    }
    let user = load_user(&state, id).await?;
    let device = if req.device_name.is_empty() {
        "Android"
    } else {
        req.device_name.as_str()
    };
    Ok(encode(issue_session(&state, user, device).await?))
}

pub async fn refresh(State(state): State<AppState>, body: Bytes) -> ApiResult<Response> {
    let req: pb::RefreshRequest = decode(&body)?;
    let hash = hash_token(&req.refresh_token);
    let row = sqlx::query_as::<_, (Uuid, Uuid, String)>(
        "SELECT id, user_id, device_name FROM sessions
         WHERE refresh_hash = $1 AND revoked_at IS NULL AND expires_at > now()",
    )
    .bind(hash)
    .fetch_optional(&state.pool)
    .await?;
    let Some((session_id, user_id, device)) = row else {
        return Err(ApiError::unauthorized());
    };
    let access = random_token();
    let refresh = random_token();
    let access_exp = access_expiry();
    sqlx::query(
        "UPDATE sessions SET refresh_hash=$1, access_hash=$2, access_expires_at=$3, last_seen_at=now()
         WHERE id=$4",
    )
    .bind(hash_token(&refresh))
    .bind(hash_token(&access))
    .bind(access_exp)
    .bind(session_id)
    .execute(&state.pool)
    .await?;
    let user = load_user(&state, user_id).await?;
    Ok(encode(pb::AuthResponse {
        access_token: access,
        refresh_token: refresh,
        expires_at: access_exp.timestamp_millis(),
        user: Some(user_pb(&user, Some(user_id), true)),
        session: Some(pb::Session {
            id: session_id.to_string(),
            device_name: device,
            created_at: Utc::now().timestamp_millis(),
            last_seen_at: Utc::now().timestamp_millis(),
            current: true,
        }),
    }))
}

pub async fn logout(
    State(state): State<AppState>,
    user: AuthUser,
    body: Bytes,
) -> ApiResult<Response> {
    let req: pb::LogoutRequest = decode(&body)?;
    if req.refresh_token.is_empty() {
        sqlx::query("UPDATE sessions SET revoked_at = now() WHERE id = $1")
            .bind(user.session_id)
            .execute(&state.pool)
            .await?;
    } else {
        sqlx::query(
            "UPDATE sessions SET revoked_at = now() WHERE refresh_hash = $1 AND user_id = $2",
        )
        .bind(hash_token(&req.refresh_token))
        .bind(user.user_id)
        .execute(&state.pool)
        .await?;
    }
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: Utc::now().timestamp_millis(),
    }))
}

pub async fn list_sessions(State(state): State<AppState>, user: AuthUser) -> ApiResult<Response> {
    let rows = sqlx::query_as::<_, (Uuid, String, DateTime<Utc>, DateTime<Utc>)>(
        "SELECT id, device_name, created_at, last_seen_at FROM sessions
         WHERE user_id = $1 AND revoked_at IS NULL AND expires_at > now()
         ORDER BY last_seen_at DESC",
    )
    .bind(user.user_id)
    .fetch_all(&state.pool)
    .await?;
    Ok(encode(pb::SessionList {
        sessions: rows
            .into_iter()
            .map(|r| pb::Session {
                id: r.0.to_string(),
                device_name: r.1,
                created_at: r.2.timestamp_millis(),
                last_seen_at: r.3.timestamp_millis(),
                current: r.0 == user.session_id,
            })
            .collect(),
    }))
}

pub async fn revoke_session(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
) -> ApiResult<Response> {
    sqlx::query("UPDATE sessions SET revoked_at = now() WHERE id = $1 AND user_id = $2")
        .bind(id)
        .bind(user.user_id)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn set_push_token(
    State(state): State<AppState>,
    user: AuthUser,
    body: Bytes,
) -> ApiResult<Response> {
    let req: pb::PushTokenRequest = decode(&body)?;
    sqlx::query("UPDATE sessions SET push_token = $1 WHERE id = $2")
        .bind(req.token)
        .bind(user.session_id)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn me(State(state): State<AppState>, user: AuthUser) -> ApiResult<Response> {
    let row = load_user(&state, user.user_id).await?;
    Ok(encode(user_pb(&row, Some(user.user_id), true)))
}

pub async fn update_me(
    State(state): State<AppState>,
    user: AuthUser,
    body: Bytes,
) -> ApiResult<Response> {
    let req: pb::UpdateProfileRequest = decode(&body)?;
    if !req.display_name.is_empty() {
        sqlx::query("UPDATE users SET display_name = $1 WHERE id = $2")
            .bind(req.display_name.trim())
            .bind(user.user_id)
            .execute(&state.pool)
            .await?;
    }
    sqlx::query("UPDATE users SET bio = $1 WHERE id = $2")
        .bind(req.bio)
        .bind(user.user_id)
        .execute(&state.pool)
        .await?;
    if matches!(
        req.last_seen_privacy.as_str(),
        "everyone" | "contacts" | "nobody"
    ) {
        sqlx::query("UPDATE users SET last_seen_privacy = $1 WHERE id = $2")
            .bind(&req.last_seen_privacy)
            .bind(user.user_id)
            .execute(&state.pool)
            .await?;
    }
    me(State(state), user).await
}

pub async fn delete_me(State(state): State<AppState>, user: AuthUser) -> ApiResult<Response> {
    sqlx::query("UPDATE users SET deleted_at = now(), username = username || '_deleted_' || id::text WHERE id = $1")
        .bind(user.user_id)
        .execute(&state.pool)
        .await?;
    sqlx::query("UPDATE sessions SET revoked_at = now() WHERE user_id = $1")
        .bind(user.user_id)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

#[derive(Deserialize)]
pub struct SearchQuery {
    q: Option<String>,
    chat_id: Option<Uuid>,
    filter: Option<String>,
}

pub async fn search_users(
    State(state): State<AppState>,
    user: AuthUser,
    Query(q): Query<SearchQuery>,
) -> ApiResult<Response> {
    rate_limit(&state, &format!("search:{}", user.user_id), 40, 60).await?;
    let needle = q.q.unwrap_or_default();
    if needle.len() < 2 {
        return Ok(encode(pb::UserSearchResponse { users: vec![] }));
    }
    let rows = sqlx::query_as::<_, UserRow>(
        "SELECT id, username, display_name, bio, last_seen_at, last_seen_privacy
         FROM users
         WHERE deleted_at IS NULL AND id <> $1
           AND (username ILIKE $2 OR display_name ILIKE $2)
           AND id NOT IN (SELECT blocked_id FROM blocks WHERE user_id = $1)
           AND id NOT IN (SELECT user_id FROM blocks WHERE blocked_id = $1)
         ORDER BY username LIMIT 30",
    )
    .bind(user.user_id)
    .bind(format!("%{}%", needle))
    .fetch_all(&state.pool)
    .await?;
    Ok(encode(pb::UserSearchResponse {
        users: rows
            .iter()
            .map(|r| user_pb(r, Some(user.user_id), false))
            .collect(),
    }))
}

pub async fn get_user(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
) -> ApiResult<Response> {
    let row = load_user(&state, id).await?;
    let online = (Utc::now() - row.last_seen_at).num_seconds() < 60;
    Ok(encode(user_pb(&row, Some(user.user_id), online)))
}

pub async fn block_user(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
) -> ApiResult<Response> {
    sqlx::query("INSERT INTO blocks(user_id, blocked_id) VALUES ($1,$2) ON CONFLICT DO NOTHING")
        .bind(user.user_id)
        .bind(id)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn unblock_user(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
) -> ApiResult<Response> {
    sqlx::query("DELETE FROM blocks WHERE user_id = $1 AND blocked_id = $2")
        .bind(user.user_id)
        .bind(id)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn list_blocks(State(state): State<AppState>, user: AuthUser) -> ApiResult<Response> {
    let rows = sqlx::query_as::<_, UserRow>(
        "SELECT u.id, u.username, u.display_name, u.bio, u.last_seen_at, u.last_seen_privacy
         FROM blocks b JOIN users u ON u.id = b.blocked_id WHERE b.user_id = $1",
    )
    .bind(user.user_id)
    .fetch_all(&state.pool)
    .await?;
    Ok(encode(pb::UserSearchResponse {
        users: rows
            .iter()
            .map(|r| user_pb(r, Some(user.user_id), false))
            .collect(),
    }))
}

pub async fn report_user(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
    body: Bytes,
) -> ApiResult<Response> {
    let req: pb::ReportRequest = decode(&body)?;
    sqlx::query("INSERT INTO reports(reporter_id, target_id, reason) VALUES ($1,$2,$3)")
        .bind(user.user_id)
        .bind(id)
        .bind(req.reason)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

#[derive(sqlx::FromRow)]
struct ChatRow {
    id: Uuid,
    r#type: String,
    title: String,
    photo_id: Option<Uuid>,
    last_seq: i64,
    last_read_seq: i64,
    muted_until: Option<DateTime<Utc>>,
    archived: bool,
    pinned: bool,
    draft: String,
    role: String,
    last_text: Option<String>,
    last_at: Option<DateTime<Utc>>,
    last_sender_name: Option<String>,
    member_count: i64,
    peer_id: Option<Uuid>,
    peer_name: Option<String>,
}

async fn chat_to_pb(row: ChatRow) -> pb::Chat {
    let unread = (row.last_seq - row.last_read_seq).max(0) as i32;
    let title = if row.r#type == "direct" {
        row.peer_name.clone().unwrap_or(row.title)
    } else if row.r#type == "saved" {
        "Saved Messages".into()
    } else {
        row.title
    };
    pb::Chat {
        id: row.id.to_string(),
        r#type: row.r#type,
        title,
        photo_id: row.photo_id.map(|v| v.to_string()).unwrap_or_default(),
        last_seq: row.last_seq,
        last_read_seq: row.last_read_seq,
        unread,
        muted: row.muted_until.map(|t| t > Utc::now()).unwrap_or(false),
        archived: row.archived,
        pinned: row.pinned,
        peer_id: row.peer_id.map(|v| v.to_string()).unwrap_or_default(),
        last_text: row.last_text.unwrap_or_default(),
        last_at: row.last_at.map(|t| t.timestamp_millis()).unwrap_or(0),
        last_sender_name: row.last_sender_name.unwrap_or_default(),
        member_count: row.member_count as i32,
        draft: row.draft,
        role: row.role,
    }
}

const CHAT_SELECT: &str = r#"
SELECT c.id, c.type, c.title, c.photo_id, c.last_seq,
       m.last_read_seq, m.muted_until, m.archived, m.pinned, m.draft, m.role,
       lm.text AS last_text, lm.created_at AS last_at, su.display_name AS last_sender_name,
       (SELECT count(*) FROM members mm WHERE mm.chat_id = c.id) AS member_count,
       peer.id AS peer_id, peer.display_name AS peer_name
FROM members m
JOIN chats c ON c.id = m.chat_id
LEFT JOIN LATERAL (
  SELECT text, created_at, sender_id FROM messages
  WHERE chat_id = c.id AND deleted_at IS NULL
  ORDER BY seq DESC LIMIT 1
) lm ON true
LEFT JOIN users su ON su.id = lm.sender_id
LEFT JOIN LATERAL (
  SELECT u.id, u.display_name FROM members om
  JOIN users u ON u.id = om.user_id
  WHERE om.chat_id = c.id AND om.user_id <> m.user_id AND c.type = 'direct'
  LIMIT 1
) peer ON true
WHERE m.user_id = $1
"#;

pub async fn list_chats(State(state): State<AppState>, user: AuthUser) -> ApiResult<Response> {
    let rows = sqlx::query_as::<_, ChatRow>(sqlx::AssertSqlSafe(format!(
        "{CHAT_SELECT} ORDER BY m.pinned DESC, lm.created_at DESC NULLS LAST"
    )))
    .bind(user.user_id)
    .fetch_all(&state.pool)
    .await?;
    let mut chats = Vec::new();
    for row in rows {
        chats.push(chat_to_pb(row).await);
    }
    Ok(encode(pb::ChatList { chats }))
}

pub async fn get_chat(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
) -> ApiResult<Response> {
    require_member(&state, id, user.user_id).await?;
    let row =
        sqlx::query_as::<_, ChatRow>(sqlx::AssertSqlSafe(format!("{CHAT_SELECT} AND c.id = $2")))
            .bind(user.user_id)
            .bind(id)
            .fetch_optional(&state.pool)
            .await?
            .ok_or_else(ApiError::not_found)?;
    Ok(encode(chat_to_pb(row).await))
}

pub async fn create_chat(
    State(state): State<AppState>,
    user: AuthUser,
    body: Bytes,
) -> ApiResult<Response> {
    let req: pb::CreateChatRequest = decode(&body)?;
    match req.r#type.as_str() {
        "direct" => {
            let peer = Uuid::parse_str(&req.peer_id)
                .map_err(|_| ApiError::bad("bad_peer", "Pick a person."))?;
            if peer == user.user_id {
                return Err(ApiError::bad("bad_peer", "Pick a person."));
            }
            let blocked: Option<i32> = sqlx::query_scalar(
                "SELECT 1 FROM blocks WHERE (user_id=$1 AND blocked_id=$2) OR (user_id=$2 AND blocked_id=$1)",
            )
            .bind(user.user_id)
            .bind(peer)
            .fetch_optional(&state.pool)
            .await?;
            if blocked.is_some() {
                return Err(ApiError::forbidden());
            }
            let (lo, hi) = if user.user_id < peer {
                (user.user_id, peer)
            } else {
                (peer, user.user_id)
            };
            if let Some(existing) = sqlx::query_scalar::<_, Uuid>(
                "SELECT chat_id FROM direct_pairs WHERE user_lo=$1 AND user_hi=$2",
            )
            .bind(lo)
            .bind(hi)
            .fetch_optional(&state.pool)
            .await?
            {
                return get_chat(State(state), user, Path(existing)).await;
            }
            let mut tx = state.pool.begin().await?;
            let chat_id: Uuid = sqlx::query_scalar(
                "INSERT INTO chats(type, title, created_by) VALUES ('direct', '', $1) RETURNING id",
            )
            .bind(user.user_id)
            .fetch_one(&mut *tx)
            .await?;
            sqlx::query("INSERT INTO direct_pairs(user_lo, user_hi, chat_id) VALUES ($1,$2,$3)")
                .bind(lo)
                .bind(hi)
                .bind(chat_id)
                .execute(&mut *tx)
                .await?;
            sqlx::query("INSERT INTO members(chat_id, user_id, role) VALUES ($1,$2,'member'), ($1,$3,'member')")
                .bind(chat_id).bind(user.user_id).bind(peer).execute(&mut *tx).await?;
            sqlx::query(
                "INSERT INTO contacts(user_id, contact_id) VALUES ($1,$2) ON CONFLICT DO NOTHING",
            )
            .bind(user.user_id)
            .bind(peer)
            .execute(&mut *tx)
            .await?;
            tx.commit().await?;
            get_chat(State(state), user, Path(chat_id)).await
        }
        "group" | "channel" => {
            let limit = if req.r#type == "group" { 200 } else { 1000 };
            if req.title.trim().is_empty() {
                return Err(ApiError::bad("bad_title", "Enter a name."));
            }
            let mut members: Vec<Uuid> = req
                .member_ids
                .iter()
                .filter_map(|s| Uuid::parse_str(s).ok())
                .collect();
            members.push(user.user_id);
            members.sort();
            members.dedup();
            if members.len() as i32 > limit {
                return Err(ApiError::bad("too_many", "Too many members."));
            }
            let mut tx = state.pool.begin().await?;
            let chat_id: Uuid = sqlx::query_scalar(
                "INSERT INTO chats(type, title, created_by) VALUES ($1,$2,$3) RETURNING id",
            )
            .bind(&req.r#type)
            .bind(req.title.trim())
            .bind(user.user_id)
            .fetch_one(&mut *tx)
            .await?;
            for (i, mid) in members.iter().enumerate() {
                let role = if *mid == user.user_id {
                    "owner"
                } else {
                    "member"
                };
                sqlx::query("INSERT INTO members(chat_id, user_id, role) VALUES ($1,$2,$3)")
                    .bind(chat_id)
                    .bind(mid)
                    .bind(role)
                    .execute(&mut *tx)
                    .await?;
                let _ = i;
            }
            tx.commit().await?;
            get_chat(State(state), user, Path(chat_id)).await
        }
        _ => Err(ApiError::bad("bad_type", "Unknown chat type.")),
    }
}

pub async fn update_chat(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
    body: Bytes,
) -> ApiResult<Response> {
    let role = require_member(&state, id, user.user_id).await?;
    let req: pb::UpdateChatRequest = decode(&body)?;
    if !req.title.is_empty() {
        if role != "owner" && role != "admin" {
            return Err(ApiError::forbidden());
        }
        sqlx::query("UPDATE chats SET title = $1 WHERE id = $2")
            .bind(req.title.trim())
            .bind(id)
            .execute(&state.pool)
            .await?;
    }
    if let Some(archived) = req.archived {
        sqlx::query("UPDATE members SET archived=$1 WHERE chat_id=$2 AND user_id=$3")
            .bind(archived)
            .bind(id)
            .bind(user.user_id)
            .execute(&state.pool)
            .await?;
    }
    if let Some(pinned) = req.pinned {
        sqlx::query("UPDATE members SET pinned=$1 WHERE chat_id=$2 AND user_id=$3")
            .bind(pinned)
            .bind(id)
            .bind(user.user_id)
            .execute(&state.pool)
            .await?;
    }
    if let Some(draft) = req.draft.as_ref() {
        sqlx::query("UPDATE members SET draft=$1 WHERE chat_id=$2 AND user_id=$3")
            .bind(draft)
            .bind(id)
            .bind(user.user_id)
            .execute(&state.pool)
            .await?;
    }
    if let Some(muted) = req.muted {
        sqlx::query(
            "UPDATE members SET muted_until = CASE WHEN $1 THEN now() + interval '365 days' ELSE NULL END
             WHERE chat_id=$2 AND user_id=$3",
        )
        .bind(muted)
        .bind(id)
        .bind(user.user_id)
        .execute(&state.pool)
        .await?;
    } else if req.muted_until > 0 {
        sqlx::query("UPDATE members SET muted_until = to_timestamp($1 / 1000.0) WHERE chat_id=$2 AND user_id=$3")
            .bind(req.muted_until)
            .bind(id)
            .bind(user.user_id)
            .execute(&state.pool)
            .await?;
    }
    get_chat(State(state), user, Path(id)).await
}

pub async fn list_members(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
) -> ApiResult<Response> {
    require_member(&state, id, user.user_id).await?;
    let rows = sqlx::query_as::<_, (Uuid, String, String, String, String, DateTime<Utc>, String, String)>(
        "SELECT u.id, u.username, u.display_name, u.bio, u.last_seen_privacy, u.last_seen_at, m.role, u.last_seen_privacy
         FROM members m JOIN users u ON u.id = m.user_id WHERE m.chat_id = $1 ORDER BY m.joined_at",
    )
    .bind(id)
    .fetch_all(&state.pool)
    .await?;
    Ok(encode(pb::MemberList {
        members: rows
            .into_iter()
            .map(|r| {
                let online = (Utc::now() - r.5).num_seconds() < 60;
                pb::Member {
                    user: Some(pb::User {
                        id: r.0.to_string(),
                        username: r.1,
                        display_name: r.2,
                        bio: r.3,
                        last_seen_at: r.5.timestamp_millis(),
                        online,
                        last_seen_privacy: r.4,
                    }),
                    role: r.6,
                }
            })
            .collect(),
    }))
}

pub async fn add_member(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
    body: Bytes,
) -> ApiResult<Response> {
    let role = require_member(&state, id, user.user_id).await?;
    if role != "owner" && role != "admin" {
        return Err(ApiError::forbidden());
    }
    let req: pb::MemberChangeRequest = decode(&body)?;
    let uid =
        Uuid::parse_str(&req.user_id).map_err(|_| ApiError::bad("bad_user", "Pick a person."))?;
    let chat_type: String = sqlx::query_scalar("SELECT type FROM chats WHERE id=$1")
        .bind(id)
        .fetch_one(&state.pool)
        .await?;
    let count: i64 = sqlx::query_scalar("SELECT count(*) FROM members WHERE chat_id=$1")
        .bind(id)
        .fetch_one(&state.pool)
        .await?;
    let limit = if chat_type == "channel" { 1000 } else { 200 };
    if count >= limit {
        return Err(ApiError::bad("too_many", "This chat is full."));
    }
    sqlx::query("INSERT INTO members(chat_id, user_id, role) VALUES ($1,$2,'member') ON CONFLICT DO NOTHING")
        .bind(id).bind(uid).execute(&state.pool).await?;
    list_members(State(state), user, Path(id)).await
}

pub async fn remove_member(
    State(state): State<AppState>,
    user: AuthUser,
    Path((id, user_id)): Path<(Uuid, Uuid)>,
) -> ApiResult<Response> {
    let role = require_member(&state, id, user.user_id).await?;
    if role != "owner" && role != "admin" && user.user_id != user_id {
        return Err(ApiError::forbidden());
    }
    sqlx::query("DELETE FROM members WHERE chat_id=$1 AND user_id=$2")
        .bind(id)
        .bind(user_id)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn set_role(
    State(state): State<AppState>,
    user: AuthUser,
    Path((id, user_id)): Path<(Uuid, Uuid)>,
    body: Bytes,
) -> ApiResult<Response> {
    let role = require_member(&state, id, user.user_id).await?;
    if role != "owner" {
        return Err(ApiError::forbidden());
    }
    let req: pb::MemberChangeRequest = decode(&body)?;
    if !matches!(req.role.as_str(), "admin" | "member") {
        return Err(ApiError::bad("bad_role", "Unknown role."));
    }
    sqlx::query("UPDATE members SET role=$1 WHERE chat_id=$2 AND user_id=$3 AND role <> 'owner'")
        .bind(&req.role)
        .bind(id)
        .bind(user_id)
        .execute(&state.pool)
        .await?;
    list_members(State(state), user, Path(id)).await
}

pub async fn leave_chat(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
) -> ApiResult<Response> {
    require_member(&state, id, user.user_id).await?;
    sqlx::query("DELETE FROM members WHERE chat_id=$1 AND user_id=$2")
        .bind(id)
        .bind(user.user_id)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

#[derive(sqlx::FromRow)]
struct MsgRow {
    id: Uuid,
    chat_id: Uuid,
    seq: i64,
    sender_id: Uuid,
    sender_name: String,
    client_msg_id: String,
    r#type: String,
    text: String,
    reply_to: Option<Uuid>,
    forwarded_from: Option<Uuid>,
    created_at: DateTime<Utc>,
    edited_at: Option<DateTime<Utc>>,
    deleted_at: Option<DateTime<Utc>>,
    pinned: bool,
    media_id: Option<Uuid>,
    mime: Option<String>,
    size: Option<i64>,
    sha256: Option<String>,
    width: Option<i32>,
    height: Option<i32>,
    duration_ms: Option<i32>,
    placeholder: Option<Vec<u8>>,
}

async fn reactions_for(state: &AppState, message_id: Uuid) -> ApiResult<Vec<pb::Reaction>> {
    let rows = sqlx::query_as::<_, (String, Uuid)>(
        "SELECT emoji, user_id FROM reactions WHERE message_id=$1",
    )
    .bind(message_id)
    .fetch_all(&state.pool)
    .await?;
    Ok(rows
        .into_iter()
        .map(|r| pb::Reaction {
            emoji: r.0,
            user_id: r.1.to_string(),
        })
        .collect())
}

async fn msg_pb(state: &AppState, row: MsgRow, read_seq: i64) -> ApiResult<pb::Message> {
    let media = row.media_id.map(|id| pb::Media {
        id: id.to_string(),
        mime: row.mime.clone().unwrap_or_default(),
        size: row.size.unwrap_or(0),
        sha256: row.sha256.clone().unwrap_or_default(),
        width: row.width.unwrap_or(0),
        height: row.height.unwrap_or(0),
        duration_ms: row.duration_ms.unwrap_or(0),
        placeholder: row.placeholder.clone().unwrap_or_default(),
    });
    let deleted = row.deleted_at.is_some();
    Ok(pb::Message {
        id: row.id.to_string(),
        chat_id: row.chat_id.to_string(),
        seq: row.seq,
        sender_id: row.sender_id.to_string(),
        sender_name: row.sender_name,
        client_msg_id: row.client_msg_id,
        r#type: row.r#type,
        text: if deleted { String::new() } else { row.text },
        reply_to: row.reply_to.map(|v| v.to_string()).unwrap_or_default(),
        forwarded_from: row
            .forwarded_from
            .map(|v| v.to_string())
            .unwrap_or_default(),
        created_at: row.created_at.timestamp_millis(),
        edited_at: row.edited_at.map(|t| t.timestamp_millis()).unwrap_or(0),
        deleted_at: row.deleted_at.map(|t| t.timestamp_millis()).unwrap_or(0),
        reactions: if deleted {
            vec![]
        } else {
            reactions_for(state, row.id).await?
        },
        media: if deleted { None } else { media },
        pinned: row.pinned,
        state: if row.seq <= read_seq {
            "read".into()
        } else {
            "sent".into()
        },
    })
}

const MSG_SELECT: &str = r#"
SELECT m.id, m.chat_id, m.seq, m.sender_id, u.display_name AS sender_name, m.client_msg_id,
       m.type, m.text, m.reply_to, m.forwarded_from, m.created_at, m.edited_at, m.deleted_at, m.pinned,
       md.id AS media_id, md.mime, md.size, md.sha256, md.width, md.height, md.duration_ms, md.placeholder
FROM messages m
JOIN users u ON u.id = m.sender_id
LEFT JOIN media md ON md.id = m.media_id
"#;

#[derive(Deserialize)]
pub struct PageQuery {
    before_seq: Option<i64>,
    limit: Option<i64>,
}

pub async fn list_messages(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
    Query(q): Query<PageQuery>,
) -> ApiResult<Response> {
    require_member(&state, id, user.user_id).await?;
    let limit = q.limit.unwrap_or(50).clamp(1, 50);
    let before = q.before_seq.unwrap_or(i64::MAX);
    let rows = sqlx::query_as::<_, MsgRow>(sqlx::AssertSqlSafe(format!(
        "{MSG_SELECT}
         WHERE m.chat_id=$1 AND m.seq < $2
           AND NOT EXISTS (SELECT 1 FROM hidden_messages h WHERE h.user_id=$3 AND h.message_id=m.id)
         ORDER BY m.seq DESC LIMIT $4"
    )))
    .bind(id)
    .bind(before)
    .bind(user.user_id)
    .bind(limit + 1)
    .fetch_all(&state.pool)
    .await?;
    let has_more = rows.len() as i64 > limit;
    let read_seq: i64 = sqlx::query_scalar(
        "SELECT COALESCE(MAX(last_read_seq),0) FROM members WHERE chat_id=$1 AND user_id<>$2",
    )
    .bind(id)
    .bind(user.user_id)
    .fetch_one(&state.pool)
    .await?;
    let mut messages = Vec::new();
    for row in rows.into_iter().take(limit as usize) {
        messages.push(msg_pb(&state, row, read_seq).await?);
    }
    messages.reverse();
    Ok(encode(pb::MessagePage { messages, has_more }))
}

async fn insert_message(
    state: &AppState,
    user_id: Uuid,
    chat_id: Uuid,
    req: &pb::SendMessageRequest,
    forwarded_from: Option<Uuid>,
) -> ApiResult<pb::Message> {
    if let Some(existing) = sqlx::query_as::<_, MsgRow>(sqlx::AssertSqlSafe(format!(
        "{MSG_SELECT} WHERE m.sender_id=$1 AND m.client_msg_id=$2"
    )))
    .bind(user_id)
    .bind(&req.client_msg_id)
    .fetch_optional(&state.pool)
    .await?
    {
        return msg_pb(state, existing, 0).await;
    }
    let chat_type: String = sqlx::query_scalar("SELECT type FROM chats WHERE id=$1")
        .bind(chat_id)
        .fetch_one(&state.pool)
        .await?;
    let role = require_member(state, chat_id, user_id).await?;
    if chat_type == "channel" && role != "owner" && role != "admin" {
        return Err(ApiError::forbidden());
    }
    let mut tx = state.pool.begin().await?;
    let seq: i64 = sqlx::query_scalar(
        "UPDATE chats SET last_seq = last_seq + 1 WHERE id=$1 RETURNING last_seq",
    )
    .bind(chat_id)
    .fetch_one(&mut *tx)
    .await?;
    let media_id = if req.media_id.is_empty() {
        None
    } else {
        let id = Uuid::parse_str(&req.media_id)
            .map_err(|_| ApiError::bad("bad_media", "File is missing."))?;
        if forwarded_from.is_some() {
            require_media_access(state, user_id, id).await?;
        } else {
            require_owned_media(state, user_id, id).await?;
        }
        Some(id)
    };
    let reply = if req.reply_to.is_empty() {
        None
    } else {
        Uuid::parse_str(&req.reply_to).ok()
    };
    let msg_id: Uuid = sqlx::query_scalar(
        "INSERT INTO messages(chat_id, seq, sender_id, client_msg_id, type, text, media_id, reply_to, forwarded_from)
         VALUES ($1,$2,$3,$4,$5,$6,$7,$8,$9) RETURNING id",
    )
    .bind(chat_id)
    .bind(seq)
    .bind(user_id)
    .bind(&req.client_msg_id)
    .bind(if req.r#type.is_empty() { "text" } else { req.r#type.as_str() })
    .bind(&req.text)
    .bind(media_id)
    .bind(reply)
    .bind(forwarded_from)
    .fetch_one(&mut *tx)
    .await?;
    let members: Vec<Uuid> = sqlx::query_scalar("SELECT user_id FROM members WHERE chat_id=$1")
        .bind(chat_id)
        .fetch_all(&mut *tx)
        .await?;
    let payload = pb::Message {
        id: msg_id.to_string(),
        chat_id: chat_id.to_string(),
        seq,
        ..Default::default()
    }
    .encode_to_vec();
    fanout(&mut tx, &members, "message", payload).await?;
    tx.commit().await?;
    notify(state, &members).await;
    let row =
        sqlx::query_as::<_, MsgRow>(sqlx::AssertSqlSafe(format!("{MSG_SELECT} WHERE m.id=$1")))
            .bind(msg_id)
            .fetch_one(&state.pool)
            .await?;
    msg_pb(state, row, 0).await
}

pub async fn send_message(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
    body: Bytes,
) -> ApiResult<Response> {
    rate_limit(&state, &format!("send:{}", user.user_id), 60, 60).await?;
    let req: pb::SendMessageRequest = decode(&body)?;
    if req.client_msg_id.is_empty() {
        return Err(ApiError::bad("bad_id", "Missing message id."));
    }
    if req.text.len() > 8000 {
        return Err(ApiError::bad("too_long", "Message is too long."));
    }
    Ok(encode(
        insert_message(&state, user.user_id, id, &req, None).await?,
    ))
}

pub async fn edit_message(
    State(state): State<AppState>,
    user: AuthUser,
    Path((chat_id, mid)): Path<(Uuid, Uuid)>,
    body: Bytes,
) -> ApiResult<Response> {
    require_member(&state, chat_id, user.user_id).await?;
    let req: pb::EditMessageRequest = decode(&body)?;
    let updated = sqlx::query(
        "UPDATE messages SET text=$1, edited_at=now() WHERE id=$2 AND chat_id=$3 AND sender_id=$4 AND deleted_at IS NULL",
    )
    .bind(&req.text).bind(mid).bind(chat_id).bind(user.user_id)
    .execute(&state.pool).await?;
    if updated.rows_affected() == 0 {
        return Err(ApiError::forbidden());
    }
    let members = chat_member_ids(&state, chat_id).await?;
    let mut tx = state.pool.begin().await?;
    fanout(&mut tx, &members, "edit", mid.as_bytes().to_vec()).await?;
    tx.commit().await?;
    notify(&state, &members).await;
    let row =
        sqlx::query_as::<_, MsgRow>(sqlx::AssertSqlSafe(format!("{MSG_SELECT} WHERE m.id=$1")))
            .bind(mid)
            .fetch_one(&state.pool)
            .await?;
    Ok(encode(msg_pb(&state, row, 0).await?))
}

pub async fn delete_message(
    State(state): State<AppState>,
    user: AuthUser,
    Path((chat_id, mid)): Path<(Uuid, Uuid)>,
    body: Bytes,
) -> ApiResult<Response> {
    let role = require_member(&state, chat_id, user.user_id).await?;
    let req: pb::DeleteMessageRequest = decode(&body)?;
    if req.for_everyone {
        let sender: Uuid =
            sqlx::query_scalar("SELECT sender_id FROM messages WHERE id=$1 AND chat_id=$2")
                .bind(mid)
                .bind(chat_id)
                .fetch_optional(&state.pool)
                .await?
                .ok_or_else(ApiError::not_found)?;
        if sender != user.user_id && role != "owner" && role != "admin" {
            return Err(ApiError::forbidden());
        }
        sqlx::query("UPDATE messages SET deleted_at=now(), text='' WHERE id=$1")
            .bind(mid)
            .execute(&state.pool)
            .await?;
        let members = chat_member_ids(&state, chat_id).await?;
        let mut tx = state.pool.begin().await?;
        fanout(&mut tx, &members, "delete", mid.as_bytes().to_vec()).await?;
        tx.commit().await?;
        notify(&state, &members).await;
    } else {
        sqlx::query("INSERT INTO hidden_messages(user_id, message_id) VALUES ($1,$2) ON CONFLICT DO NOTHING")
            .bind(user.user_id).bind(mid).execute(&state.pool).await?;
    }
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn forward_message(
    State(state): State<AppState>,
    user: AuthUser,
    Path((chat_id, mid)): Path<(Uuid, Uuid)>,
    body: Bytes,
) -> ApiResult<Response> {
    require_member(&state, chat_id, user.user_id).await?;
    let req: pb::ForwardRequest = decode(&body)?;
    let to =
        Uuid::parse_str(&req.to_chat_id).map_err(|_| ApiError::bad("bad_chat", "Pick a chat."))?;
    require_member(&state, to, user.user_id).await?;
    let src = sqlx::query_as::<_, (String, String, Option<Uuid>)>(
        "SELECT type, text, media_id FROM messages WHERE id=$1 AND chat_id=$2 AND deleted_at IS NULL",
    )
    .bind(mid).bind(chat_id).fetch_optional(&state.pool).await?
    .ok_or_else(ApiError::not_found)?;
    let send = pb::SendMessageRequest {
        client_msg_id: req.client_msg_id,
        r#type: src.0,
        text: src.1,
        reply_to: String::new(),
        media_id: src.2.map(|v| v.to_string()).unwrap_or_default(),
    };
    Ok(encode(
        insert_message(&state, user.user_id, to, &send, Some(mid)).await?,
    ))
}

pub async fn react_message(
    State(state): State<AppState>,
    user: AuthUser,
    Path((chat_id, mid)): Path<(Uuid, Uuid)>,
    body: Bytes,
) -> ApiResult<Response> {
    require_member(&state, chat_id, user.user_id).await?;
    let req: pb::ReactRequest = decode(&body)?;
    if req.emoji.is_empty() {
        sqlx::query("DELETE FROM reactions WHERE message_id=$1 AND user_id=$2")
            .bind(mid)
            .bind(user.user_id)
            .execute(&state.pool)
            .await?;
    } else {
        sqlx::query(
            "INSERT INTO reactions(message_id, user_id, emoji) VALUES ($1,$2,$3)
             ON CONFLICT (message_id, user_id) DO UPDATE SET emoji=EXCLUDED.emoji",
        )
        .bind(mid)
        .bind(user.user_id)
        .bind(&req.emoji)
        .execute(&state.pool)
        .await?;
    }
    let members = chat_member_ids(&state, chat_id).await?;
    let mut tx = state.pool.begin().await?;
    fanout(&mut tx, &members, "reaction", mid.as_bytes().to_vec()).await?;
    tx.commit().await?;
    notify(&state, &members).await;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn pin_message(
    State(state): State<AppState>,
    user: AuthUser,
    Path((chat_id, mid)): Path<(Uuid, Uuid)>,
) -> ApiResult<Response> {
    let role = require_member(&state, chat_id, user.user_id).await?;
    let chat_type: String = sqlx::query_scalar("SELECT type FROM chats WHERE id=$1")
        .bind(chat_id)
        .fetch_one(&state.pool)
        .await?;
    if chat_type != "direct" && chat_type != "saved" && role != "owner" && role != "admin" {
        return Err(ApiError::forbidden());
    }
    sqlx::query("UPDATE messages SET pinned = NOT pinned WHERE id=$1 AND chat_id=$2")
        .bind(mid)
        .bind(chat_id)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn mark_read(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
    body: Bytes,
) -> ApiResult<Response> {
    require_member(&state, id, user.user_id).await?;
    let req: pb::ReadRequest = decode(&body)?;
    sqlx::query("UPDATE members SET last_read_seq = GREATEST(last_read_seq, $1) WHERE chat_id=$2 AND user_id=$3")
        .bind(req.seq).bind(id).bind(user.user_id).execute(&state.pool).await?;
    let members = chat_member_ids(&state, id).await?;
    let mut tx = state.pool.begin().await?;
    fanout(&mut tx, &members, "read", id.as_bytes().to_vec()).await?;
    tx.commit().await?;
    notify(&state, &members).await;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn typing(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
    body: Bytes,
) -> ApiResult<Response> {
    require_member(&state, id, user.user_id).await?;
    let req: pb::TypingRequest = decode(&body)?;
    if req.typing {
        let members = chat_member_ids(&state, id).await?;
        for mid in members {
            if mid != user.user_id {
                let _ = state.live.send(LiveEvent {
                    user_id: mid,
                    kind: "typing".into(),
                    chat_id: Some(id),
                    from_user: Some(user.user_id),
                });
            }
        }
    }
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn media_begin(
    State(state): State<AppState>,
    user: AuthUser,
    body: Bytes,
) -> ApiResult<Response> {
    rate_limit(&state, &format!("upload:{}", user.user_id), 30, 60).await?;
    let req: pb::MediaBeginRequest = decode(&body)?;
    if req.size <= 0 || req.size > MAX_FILE {
        return Err(ApiError::bad("too_big", "File is too large."));
    }
    let used: i64 =
        sqlx::query_scalar("SELECT COALESCE(SUM(size),0)::bigint FROM media WHERE owner_id=$1")
            .bind(user.user_id)
            .fetch_one(&state.pool)
            .await?;
    if used + req.size > MAX_USER_BYTES {
        return Err(ApiError::bad("quota", "Storage limit reached."));
    }
    if let Some(existing) = sqlx::query_scalar::<_, Uuid>(
        "SELECT id FROM media WHERE owner_id=$1 AND sha256=$2 AND finished LIMIT 1",
    )
    .bind(user.user_id)
    .bind(&req.sha256)
    .fetch_optional(&state.pool)
    .await?
    {
        return Ok(encode(pb::MediaBeginResponse {
            media_id: existing.to_string(),
            chunk_size: CHUNK,
            already_present: true,
        }));
    }
    let id: Uuid = sqlx::query_scalar(
        "INSERT INTO media(owner_id, mime, size, sha256, width, height, duration_ms, placeholder)
         VALUES ($1,$2,$3,$4,$5,$6,$7,$8) RETURNING id",
    )
    .bind(user.user_id)
    .bind(&req.mime)
    .bind(req.size)
    .bind(&req.sha256)
    .bind(req.width)
    .bind(req.height)
    .bind(req.duration_ms)
    .bind(&req.placeholder)
    .fetch_one(&state.pool)
    .await?;
    Ok(encode(pb::MediaBeginResponse {
        media_id: id.to_string(),
        chunk_size: CHUNK,
        already_present: false,
    }))
}

pub async fn media_chunk(
    State(state): State<AppState>,
    user: AuthUser,
    Path((id, idx)): Path<(Uuid, i32)>,
    body: Bytes,
) -> ApiResult<Response> {
    let row = sqlx::query_as::<_, (Uuid, i64, bool)>(
        "SELECT owner_id, size, finished FROM media WHERE id=$1",
    )
    .bind(id)
    .fetch_optional(&state.pool)
    .await?
    .ok_or_else(ApiError::not_found)?;
    if row.0 != user.user_id {
        return Err(ApiError::forbidden());
    }
    if row.2 {
        return Err(ApiError::bad("finished", "Upload is already finished."));
    }
    let max_idx = ((row.1 + i64::from(CHUNK) - 1) / i64::from(CHUNK)) as i32;
    if idx < 0 || idx >= max_idx {
        return Err(ApiError::bad("bad_chunk", "Chunk is out of range."));
    }
    if body.is_empty() || body.len() > CHUNK as usize {
        return Err(ApiError::bad("too_big", "Chunk is too large."));
    }
    let stored: i64 = sqlx::query_scalar(
        "SELECT COALESCE(SUM(octet_length(bytes)),0)::bigint FROM media_chunks WHERE media_id=$1",
    )
    .bind(id)
    .fetch_one(&state.pool)
    .await?;
    let previous: i64 = sqlx::query_scalar(
        "SELECT COALESCE(octet_length(bytes),0)::bigint FROM media_chunks WHERE media_id=$1 AND idx=$2",
    )
    .bind(id)
    .bind(idx)
    .fetch_optional(&state.pool)
    .await?
    .unwrap_or(0);
    if stored - previous + body.len() as i64 > row.1 {
        return Err(ApiError::bad("too_big", "Upload is larger than declared."));
    }
    sqlx::query(
        "INSERT INTO media_chunks(media_id, idx, bytes) VALUES ($1,$2,$3)
         ON CONFLICT (media_id, idx) DO UPDATE SET bytes=EXCLUDED.bytes",
    )
    .bind(id)
    .bind(idx)
    .bind(body.as_ref())
    .execute(&state.pool)
    .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn media_finish(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
) -> ApiResult<Response> {
    let row = sqlx::query_as::<_, (Uuid, i64, String)>(
        "SELECT owner_id, size, sha256 FROM media WHERE id=$1",
    )
    .bind(id)
    .fetch_optional(&state.pool)
    .await?
    .ok_or_else(ApiError::not_found)?;
    if row.0 != user.user_id {
        return Err(ApiError::forbidden());
    }
    let chunks = sqlx::query_as::<_, (i32, Vec<u8>)>(
        "SELECT idx, bytes FROM media_chunks WHERE media_id=$1 ORDER BY idx",
    )
    .bind(id)
    .fetch_all(&state.pool)
    .await?;
    let mut hasher = sha2::Sha256::new();
    use sha2::Digest;
    let mut total = 0i64;
    for (i, (idx, bytes)) in chunks.iter().enumerate() {
        if *idx != i as i32 {
            return Err(ApiError::bad("missing_chunk", "Upload is incomplete."));
        }
        hasher.update(bytes);
        total += bytes.len() as i64;
    }
    if total != row.1 {
        return Err(ApiError::bad("size_mismatch", "Upload is incomplete."));
    }
    let digest = hex::encode(hasher.finalize());
    if digest != row.2 {
        return Err(ApiError::bad("checksum", "File checksum did not match."));
    }
    sqlx::query("UPDATE media SET finished=true WHERE id=$1")
        .bind(id)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Media {
        id: id.to_string(),
        mime: String::new(),
        size: row.1,
        sha256: row.2,
        width: 0,
        height: 0,
        duration_ms: 0,
        placeholder: vec![],
    }))
}

pub async fn media_download(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
    headers: HeaderMap,
) -> ApiResult<Response> {
    let allowed: Option<i32> = sqlx::query_scalar(
        "SELECT 1 FROM media md
         WHERE md.id=$1 AND md.finished AND (
           md.owner_id=$2 OR EXISTS (
             SELECT 1 FROM messages m JOIN members mb ON mb.chat_id=m.chat_id
             WHERE m.media_id=md.id AND mb.user_id=$2
           )
         )",
    )
    .bind(id)
    .bind(user.user_id)
    .fetch_optional(&state.pool)
    .await?;
    if allowed.is_none() {
        return Err(ApiError::forbidden());
    }
    let mime: String = sqlx::query_scalar("SELECT mime FROM media WHERE id=$1")
        .bind(id)
        .fetch_one(&state.pool)
        .await?;
    let chunks = sqlx::query_scalar::<_, Vec<u8>>(
        "SELECT bytes FROM media_chunks WHERE media_id=$1 ORDER BY idx",
    )
    .bind(id)
    .fetch_all(&state.pool)
    .await?;
    let mut data = Vec::new();
    for c in chunks {
        data.extend(c);
    }
    let total = data.len();
    if let Some(range) = headers.get(header::RANGE).and_then(|v| v.to_str().ok()) {
        if let Some(spec) = range.strip_prefix("bytes=") {
            let mut parts = spec.split('-');
            let start: usize = parts.next().unwrap_or("0").parse().unwrap_or(0);
            let end: usize = parts
                .next()
                .and_then(|s| if s.is_empty() { None } else { s.parse().ok() })
                .unwrap_or(total.saturating_sub(1));
            let end = end.min(total.saturating_sub(1));
            if start <= end && start < total {
                let slice = data[start..=end].to_vec();
                let mut res = (StatusCode::PARTIAL_CONTENT, slice).into_response();
                res.headers_mut()
                    .insert(header::CONTENT_TYPE, mime.parse().unwrap());
                res.headers_mut()
                    .insert(header::ACCEPT_RANGES, "bytes".parse().unwrap());
                res.headers_mut().insert(
                    header::CACHE_CONTROL,
                    "public, max-age=31536000, immutable".parse().unwrap(),
                );
                res.headers_mut().insert(
                    header::CONTENT_RANGE,
                    format!("bytes {start}-{end}/{total}").parse().unwrap(),
                );
                return Ok(res);
            }
        }
    }
    let mut res = (StatusCode::OK, data).into_response();
    res.headers_mut().insert(
        header::CONTENT_TYPE,
        mime.parse()
            .unwrap_or(header::HeaderValue::from_static("application/octet-stream")),
    );
    res.headers_mut()
        .insert(header::ACCEPT_RANGES, "bytes".parse().unwrap());
    res.headers_mut().insert(
        header::CACHE_CONTROL,
        "public, max-age=31536000, immutable".parse().unwrap(),
    );
    Ok(res)
}

#[derive(Deserialize)]
pub struct SyncQuery {
    after: Option<i64>,
}

pub async fn sync(
    State(state): State<AppState>,
    user: AuthUser,
    Query(q): Query<SyncQuery>,
) -> ApiResult<Response> {
    let after = q.after.unwrap_or(0);
    let rows = sqlx::query_as::<_, (i64, String, Vec<u8>, DateTime<Utc>)>(
        "SELECT pts, type, payload, created_at FROM updates WHERE user_id=$1 AND pts > $2 ORDER BY pts LIMIT 200",
    )
    .bind(user.user_id).bind(after).fetch_all(&state.pool).await?;
    let pts = rows.last().map(|r| r.0).unwrap_or(after);
    Ok(encode(pb::SyncResponse {
        pts,
        updates: rows
            .into_iter()
            .map(|r| pb::Update {
                pts: r.0,
                r#type: r.1,
                payload: r.2,
                created_at: r.3.timestamp_millis(),
            })
            .collect(),
    }))
}

fn live_event(ev: LiveEvent) -> pb::LiveSignal {
    pb::LiveSignal {
        kind: ev.kind,
        chat_id: ev.chat_id.map(|v| v.to_string()).unwrap_or_default(),
        user_id: ev.from_user.map(|v| v.to_string()).unwrap_or_default(),
    }
}

pub async fn live_sse(
    State(state): State<AppState>,
    user: AuthUser,
) -> Sse<impl futures::Stream<Item = Result<Event, Infallible>>> {
    let rx = state.live.subscribe();
    let uid = user.user_id;
    let stream = BroadcastStream::new(rx).filter_map(move |msg| {
        let uid = uid;
        async move {
            match msg {
                Ok(ev) if ev.user_id == uid => {
                    let payload = live_event(ev).encode_to_vec();
                    Some(Ok(Event::default().data(hex::encode(payload))))
                }
                _ => None,
            }
        }
    });
    Sse::new(stream).keep_alive(KeepAlive::new().interval(Duration::from_secs(15)))
}

pub async fn live_ws(
    ws: WebSocketUpgrade,
    State(state): State<AppState>,
    user: AuthUser,
) -> Response {
    ws.on_upgrade(move |socket| handle_ws(socket, state, user.user_id))
}

async fn handle_ws(mut socket: WebSocket, state: AppState, user_id: Uuid) {
    let mut rx = state.live.subscribe();
    loop {
        tokio::select! {
            incoming = socket.recv() => {
                match incoming {
                    Some(Ok(WsMessage::Ping(p))) => { let _ = socket.send(WsMessage::Pong(p)).await; }
                    Some(Ok(WsMessage::Close(_))) | None => break,
                    Some(Err(_)) => break,
                    _ => {}
                }
            }
            event = rx.recv() => {
                match event {
                    Ok(ev) if ev.user_id == user_id => {
                        let bytes = live_event(ev).encode_to_vec();
                        if socket.send(WsMessage::Binary(bytes.into())).await.is_err() { break; }
                    }
                    Ok(_) => {}
                    Err(_) => break,
                }
            }
        }
    }
}

#[derive(Deserialize)]
pub struct PollQuery {
    timeout_ms: Option<u64>,
}

pub async fn live_poll(
    State(state): State<AppState>,
    user: AuthUser,
    Query(q): Query<PollQuery>,
) -> ApiResult<Response> {
    let timeout = q.timeout_ms.unwrap_or(25000).min(25000);
    let mut rx = state.live.subscribe();
    let deadline = tokio::time::Instant::now() + Duration::from_millis(timeout);
    loop {
        let left = deadline.saturating_duration_since(tokio::time::Instant::now());
        if left.is_zero() {
            return Ok(encode(pb::LiveSignal {
                kind: "idle".into(),
                chat_id: String::new(),
                user_id: String::new(),
            }));
        }
        match tokio::time::timeout(left, rx.recv()).await {
            Ok(Ok(ev)) if ev.user_id == user.user_id => return Ok(encode(live_event(ev))),
            Ok(Ok(_)) => continue,
            _ => {
                return Ok(encode(pb::LiveSignal {
                    kind: "idle".into(),
                    chat_id: String::new(),
                    user_id: String::new(),
                }))
            }
        }
    }
}

pub async fn search(
    State(state): State<AppState>,
    user: AuthUser,
    Query(q): Query<SearchQuery>,
) -> ApiResult<Response> {
    let needle = q.q.unwrap_or_default();
    let filter = q.filter.unwrap_or_else(|| "all".into());
    let chats = sqlx::query_as::<_, ChatRow>(sqlx::AssertSqlSafe(format!(
        "{CHAT_SELECT} AND (c.title ILIKE $2 OR peer.display_name ILIKE $2) LIMIT 20"
    )))
    .bind(user.user_id)
    .bind(format!("%{needle}%"))
    .fetch_all(&state.pool)
    .await?;
    let mut chat_pbs = Vec::new();
    for row in chats {
        chat_pbs.push(chat_to_pb(row).await);
    }
    let type_clause = match filter.as_str() {
        "photo" => "AND m.type='photo'",
        "file" => "AND m.type='file'",
        "link" => "AND m.text ILIKE '%http%'",
        _ => "",
    };
    let chat_clause = if q.chat_id.is_some() {
        "AND m.chat_id = $3"
    } else {
        ""
    };
    let mut query = sqlx::query_as::<_, MsgRow>(sqlx::AssertSqlSafe(format!(
        "{MSG_SELECT}
         JOIN members mb ON mb.chat_id = m.chat_id AND mb.user_id=$1
         WHERE m.deleted_at IS NULL AND m.text ILIKE $2 {type_clause} {chat_clause}
         ORDER BY m.created_at DESC LIMIT 40"
    )))
    .bind(user.user_id)
    .bind(format!("%{needle}%"));
    if let Some(chat_id) = q.chat_id {
        query = query.bind(chat_id);
    }
    let rows = query.fetch_all(&state.pool).await?;
    let mut messages = Vec::new();
    for row in rows {
        messages.push(msg_pb(&state, row, 0).await?);
    }
    Ok(encode(pb::SearchResponse {
        chats: chat_pbs,
        messages,
    }))
}

pub async fn list_folders(State(state): State<AppState>, user: AuthUser) -> ApiResult<Response> {
    let rows = sqlx::query_as::<_, (Uuid, String, Vec<Uuid>)>(
        "SELECT id, title, chat_ids FROM folders WHERE user_id=$1 ORDER BY title",
    )
    .bind(user.user_id)
    .fetch_all(&state.pool)
    .await?;
    Ok(encode(pb::FolderList {
        folders: rows
            .into_iter()
            .map(|r| pb::Folder {
                id: r.0.to_string(),
                title: r.1,
                chat_ids: r.2.into_iter().map(|v| v.to_string()).collect(),
            })
            .collect(),
    }))
}

pub async fn upsert_folder(
    State(state): State<AppState>,
    user: AuthUser,
    body: Bytes,
) -> ApiResult<Response> {
    let req: pb::FolderUpsertRequest = decode(&body)?;
    let ids: Vec<Uuid> = req
        .chat_ids
        .iter()
        .filter_map(|s| Uuid::parse_str(s).ok())
        .collect();
    if req.id.is_empty() {
        sqlx::query("INSERT INTO folders(user_id, title, chat_ids) VALUES ($1,$2,$3)")
            .bind(user.user_id)
            .bind(req.title)
            .bind(&ids)
            .execute(&state.pool)
            .await?;
    } else {
        let id =
            Uuid::parse_str(&req.id).map_err(|_| ApiError::bad("bad_id", "Unknown folder."))?;
        sqlx::query("UPDATE folders SET title=$1, chat_ids=$2 WHERE id=$3 AND user_id=$4")
            .bind(req.title)
            .bind(&ids)
            .bind(id)
            .bind(user.user_id)
            .execute(&state.pool)
            .await?;
    }
    list_folders(State(state), user).await
}

pub async fn delete_folder(
    State(state): State<AppState>,
    user: AuthUser,
    Path(id): Path<Uuid>,
) -> ApiResult<Response> {
    sqlx::query("DELETE FROM folders WHERE id=$1 AND user_id=$2")
        .bind(id)
        .bind(user.user_id)
        .execute(&state.pool)
        .await?;
    Ok(encode(pb::Health {
        status: "ok".into(),
        time: 0,
    }))
}

pub async fn get_privacy(State(state): State<AppState>, user: AuthUser) -> ApiResult<Response> {
    let row = sqlx::query_as::<_, (String, String)>(
        "SELECT last_seen_privacy, group_invite_privacy FROM users WHERE id=$1",
    )
    .bind(user.user_id)
    .fetch_one(&state.pool)
    .await?;
    Ok(encode(pb::PrivacySettings {
        last_seen: row.0,
        group_invites: row.1,
    }))
}

pub async fn update_privacy(
    State(state): State<AppState>,
    user: AuthUser,
    body: Bytes,
) -> ApiResult<Response> {
    let req: pb::PrivacySettings = decode(&body)?;
    if matches!(req.last_seen.as_str(), "everyone" | "contacts" | "nobody") {
        sqlx::query("UPDATE users SET last_seen_privacy=$1 WHERE id=$2")
            .bind(&req.last_seen)
            .bind(user.user_id)
            .execute(&state.pool)
            .await?;
    }
    if matches!(
        req.group_invites.as_str(),
        "everyone" | "contacts" | "nobody"
    ) {
        sqlx::query("UPDATE users SET group_invite_privacy=$1 WHERE id=$2")
            .bind(&req.group_invites)
            .bind(user.user_id)
            .execute(&state.pool)
            .await?;
    }
    get_privacy(State(state), user).await
}

fn admin_ok(state: &AppState, headers: &HeaderMap) -> bool {
    if state.admin_password.is_empty() {
        return false;
    }
    let header_pw = headers
        .get("x-admin-password")
        .and_then(|v| v.to_str().ok());
    let bearer = headers
        .get(header::AUTHORIZATION)
        .and_then(|v| v.to_str().ok())
        .map(|v| v.strip_prefix("Bearer ").unwrap_or(v));
    header_pw == Some(state.admin_password.as_str())
        || bearer == Some(state.admin_password.as_str())
}

pub async fn admin_page(State(state): State<AppState>, headers: HeaderMap) -> Response {
    if !admin_ok(&state, &headers) {
        return (
            StatusCode::UNAUTHORIZED,
            Html("<p>Admin password required.</p>".to_string()),
        )
            .into_response();
    }
    Html(
        r#"<!doctype html><meta charset="utf-8"><title>Reports</title>
    <body style="font-family:sans-serif;background:#F4FBF8;color:#161D1B;padding:24px">
    <h1>Reports</h1><p>Request /admin/reports with the admin password in the Authorization header.</p>
    </body>"#
            .to_string(),
    )
    .into_response()
}

pub async fn admin_reports(
    State(state): State<AppState>,
    headers: HeaderMap,
) -> ApiResult<Response> {
    if !admin_ok(&state, &headers) {
        return Err(ApiError::unauthorized());
    }
    let rows = sqlx::query_as::<_, (Uuid, Uuid, Uuid, String, DateTime<Utc>)>(
        "SELECT id, reporter_id, target_id, reason, created_at FROM reports ORDER BY created_at DESC LIMIT 200",
    )
    .fetch_all(&state.pool).await?;
    Ok(encode(pb::AdminReportList {
        reports: rows
            .into_iter()
            .map(|r| pb::AdminReport {
                id: r.0.to_string(),
                reporter_id: r.1.to_string(),
                target_id: r.2.to_string(),
                reason: r.3,
                created_at: r.4.timestamp_millis(),
            })
            .collect(),
    }))
}

fn client_ip(headers: &HeaderMap) -> String {
    headers
        .get("x-forwarded-for")
        .and_then(|v| v.to_str().ok())
        .unwrap_or("local")
        .to_string()
}
