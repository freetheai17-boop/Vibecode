use axum::body::Bytes;
use axum::http::{header, StatusCode};
use axum::response::{IntoResponse, Response};
use prost::Message;

use crate::error::{ApiError, ApiResult};

pub fn decode<T: Message + Default>(body: &Bytes) -> ApiResult<T> {
    if body.is_empty() {
        return Ok(T::default());
    }
    T::decode(body.as_ref()).map_err(|_| ApiError::bad("bad_body", "Could not read the request."))
}

pub fn encode<T: Message>(value: T) -> Response {
    let mut res = (StatusCode::OK, value.encode_to_vec()).into_response();
    res.headers_mut().insert(
        header::CONTENT_TYPE,
        axum::http::HeaderValue::from_static("application/x-protobuf"),
    );
    res
}

pub fn encode_status<T: Message>(status: StatusCode, value: T) -> Response {
    let mut res = (status, value.encode_to_vec()).into_response();
    res.headers_mut().insert(
        header::CONTENT_TYPE,
        axum::http::HeaderValue::from_static("application/x-protobuf"),
    );
    res
}
