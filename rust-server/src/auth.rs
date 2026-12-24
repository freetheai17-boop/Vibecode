use argon2::password_hash::{PasswordHash, PasswordHasher, PasswordVerifier, SaltString};
use argon2::Argon2;
use axum::extract::FromRequestParts;
use axum::http::request::Parts;
use chrono::{Duration, Utc};
use sha2::{Digest, Sha256};
use uuid::Uuid;

use crate::error::{ApiError, ApiResult};
use crate::state::AppState;

#[derive(Clone, Debug)]
pub struct AuthUser {
    pub user_id: Uuid,
    pub session_id: Uuid,
}

pub fn hash_password(password: &str) -> ApiResult<String> {
    let mut salt_bytes = [0u8; 16];
    getrandom::fill(&mut salt_bytes)
        .map_err(|_| ApiError::bad("rng", "Could not store the password."))?;
    let salt = SaltString::encode_b64(&salt_bytes)
        .map_err(|_| ApiError::bad("rng", "Could not store the password."))?;
    Argon2::default()
        .hash_password(password.as_bytes(), &salt)
        .map(|h| h.to_string())
        .map_err(|_| ApiError::bad("bad_password", "Could not store the password."))
}

pub fn verify_password(password: &str, hash: &str) -> bool {
    PasswordHash::new(hash)
        .ok()
        .and_then(|parsed| {
            Argon2::default()
                .verify_password(password.as_bytes(), &parsed)
                .ok()
        })
        .is_some()
}

pub fn random_token() -> String {
    let mut bytes = [0u8; 32];
    getrandom::fill(&mut bytes).expect("os rng");
    hex::encode(bytes)
}

pub fn hash_token(token: &str) -> String {
    hex::encode(Sha256::digest(token.as_bytes()))
}

pub fn access_expiry() -> chrono::DateTime<Utc> {
    Utc::now() + Duration::minutes(20)
}

pub fn refresh_expiry() -> chrono::DateTime<Utc> {
    Utc::now() + Duration::days(30)
}

impl FromRequestParts<AppState> for AuthUser {
    type Rejection = ApiError;

    async fn from_request_parts(
        parts: &mut Parts,
        state: &AppState,
    ) -> Result<Self, Self::Rejection> {
        let header = parts
            .headers
            .get(axum::http::header::AUTHORIZATION)
            .and_then(|v| v.to_str().ok())
            .ok_or_else(ApiError::unauthorized)?;
        let token = header
            .strip_prefix("Bearer ")
            .ok_or_else(ApiError::unauthorized)?;
        let hash = hash_token(token);
        let row = sqlx::query_as::<_, (Uuid, Uuid)>(
            "SELECT user_id, id FROM sessions
             WHERE access_hash = $1 AND revoked_at IS NULL
               AND access_expires_at > now() AND expires_at > now()",
        )
        .bind(&hash)
        .fetch_optional(&state.pool)
        .await?;
        let (user_id, session_id) = row.ok_or_else(ApiError::unauthorized)?;
        sqlx::query("UPDATE sessions SET last_seen_at = now() WHERE id = $1")
            .bind(session_id)
            .execute(&state.pool)
            .await?;
        sqlx::query("UPDATE users SET last_seen_at = now() WHERE id = $1")
            .bind(user_id)
            .execute(&state.pool)
            .await?;
        Ok(AuthUser {
            user_id,
            session_id,
        })
    }
}

pub async fn require_member(state: &AppState, chat_id: Uuid, user_id: Uuid) -> ApiResult<String> {
    let role = sqlx::query_scalar::<_, String>(
        "SELECT role FROM members WHERE chat_id = $1 AND user_id = $2",
    )
    .bind(chat_id)
    .bind(user_id)
    .fetch_optional(&state.pool)
    .await?;
    role.ok_or_else(ApiError::forbidden)
}
