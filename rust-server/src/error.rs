use axum::http::StatusCode;
use axum::response::{IntoResponse, Response};
use prost::Message;

use crate::pb;

#[derive(Debug, thiserror::Error)]
pub enum ApiError {
    #[error("{1}")]
    Msg(StatusCode, &'static str, &'static str),
    #[error(transparent)]
    Sql(#[from] sqlx::Error),
    #[error(transparent)]
    Any(#[from] anyhow::Error),
}

impl ApiError {
    pub fn unauthorized() -> Self {
        Self::Msg(StatusCode::UNAUTHORIZED, "unauthorized", "Sign in again.")
    }
    pub fn forbidden() -> Self {
        Self::Msg(StatusCode::FORBIDDEN, "forbidden", "You cannot do that.")
    }
    pub fn not_found() -> Self {
        Self::Msg(StatusCode::NOT_FOUND, "not_found", "Not found.")
    }
    pub fn bad(code: &'static str, message: &'static str) -> Self {
        Self::Msg(StatusCode::BAD_REQUEST, code, message)
    }
    pub fn conflict(code: &'static str, message: &'static str) -> Self {
        Self::Msg(StatusCode::CONFLICT, code, message)
    }
    pub fn too_many() -> Self {
        Self::Msg(
            StatusCode::TOO_MANY_REQUESTS,
            "rate_limited",
            "Too many attempts. Wait and try again.",
        )
    }
}

impl IntoResponse for ApiError {
    fn into_response(self) -> Response {
        let (status, code, message) = match self {
            ApiError::Msg(status, code, message) => (status, code, message),
            ApiError::Sql(err) => {
                tracing::error!(error = %err, "database error");
                (
                    StatusCode::INTERNAL_SERVER_ERROR,
                    "internal",
                    "Something went wrong.",
                )
            }
            ApiError::Any(err) => {
                tracing::error!(error = %err, "internal error");
                (
                    StatusCode::INTERNAL_SERVER_ERROR,
                    "internal",
                    "Something went wrong.",
                )
            }
        };
        let body = pb::Error {
            code: code.to_string(),
            message: message.to_string(),
        };
        let mut res = (status, body.encode_to_vec()).into_response();
        res.headers_mut().insert(
            axum::http::header::CONTENT_TYPE,
            axum::http::HeaderValue::from_static("application/x-protobuf"),
        );
        res
    }
}

pub type ApiResult<T> = Result<T, ApiError>;
