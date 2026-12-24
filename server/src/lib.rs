pub mod auth;
pub mod codec;
pub mod error;
pub mod routes;
pub mod state;

pub mod pb {
    include!(concat!(env!("OUT_DIR"), "/nanogram.v1.rs"));
}

use axum::extract::DefaultBodyLimit;
use axum::routing::{delete, get, patch, post};
use axum::Router;
use tower_http::compression::CompressionLayer;
use tower_http::cors::CorsLayer;
use tower_http::limit::RequestBodyLimitLayer;
use tower_http::services::{ServeDir, ServeFile};
use tower_http::trace::TraceLayer;

use crate::state::AppState;

pub fn app(state: AppState) -> Router {
    let web = state.web_dir.clone();
    let api = Router::new()
        .route("/health", get(routes::health))
        .route("/v1/health", get(routes::health))
        .route("/v1/auth/register", post(routes::register))
        .route("/v1/auth/login", post(routes::login))
        .route("/v1/auth/refresh", post(routes::refresh))
        .route("/v1/auth/logout", post(routes::logout))
        .route("/v1/auth/sessions", get(routes::list_sessions))
        .route("/v1/auth/sessions/{id}", delete(routes::revoke_session))
        .route("/v1/auth/push", post(routes::set_push_token))
        .route(
            "/v1/users/me",
            get(routes::me)
                .patch(routes::update_me)
                .delete(routes::delete_me),
        )
        .route("/v1/users/search", get(routes::search_users))
        .route("/v1/users/{id}", get(routes::get_user))
        .route(
            "/v1/users/{id}/block",
            post(routes::block_user).delete(routes::unblock_user),
        )
        .route("/v1/users/{id}/report", post(routes::report_user))
        .route("/v1/blocks", get(routes::list_blocks))
        .route(
            "/v1/chats",
            get(routes::list_chats).post(routes::create_chat),
        )
        .route(
            "/v1/chats/{id}",
            get(routes::get_chat).patch(routes::update_chat),
        )
        .route(
            "/v1/chats/{id}/members",
            get(routes::list_members).post(routes::add_member),
        )
        .route(
            "/v1/chats/{id}/members/{user_id}",
            delete(routes::remove_member).patch(routes::set_role),
        )
        .route("/v1/chats/{id}/leave", post(routes::leave_chat))
        .route("/v1/chats/{id}/read", post(routes::mark_read))
        .route("/v1/chats/{id}/typing", post(routes::typing))
        .route(
            "/v1/chats/{id}/messages",
            get(routes::list_messages).post(routes::send_message),
        )
        .route(
            "/v1/chats/{id}/messages/{mid}",
            patch(routes::edit_message).delete(routes::delete_message),
        )
        .route(
            "/v1/chats/{id}/messages/{mid}/forward",
            post(routes::forward_message),
        )
        .route(
            "/v1/chats/{id}/messages/{mid}/react",
            post(routes::react_message),
        )
        .route(
            "/v1/chats/{id}/messages/{mid}/pin",
            post(routes::pin_message),
        )
        .route("/v1/media/begin", post(routes::media_begin))
        .route(
            "/v1/media/{id}/chunk/{idx}",
            axum::routing::put(routes::media_chunk),
        )
        .route("/v1/media/{id}/finish", post(routes::media_finish))
        .route("/v1/media/{id}", get(routes::media_download))
        .route("/v1/sync", get(routes::sync))
        .route("/v1/live", get(routes::live_sse))
        .route("/v1/live/ws", get(routes::live_ws))
        .route("/v1/live/poll", get(routes::live_poll))
        .route("/v1/search", get(routes::search))
        .route(
            "/v1/folders",
            get(routes::list_folders).post(routes::upsert_folder),
        )
        .route("/v1/folders/{id}", delete(routes::delete_folder))
        .route(
            "/v1/privacy",
            get(routes::get_privacy).patch(routes::update_privacy),
        )
        .route("/admin", get(routes::admin_page))
        .route("/admin/reports", get(routes::admin_reports))
        .layer(DefaultBodyLimit::max(12 * 1024 * 1024))
        .layer(RequestBodyLimitLayer::new(12 * 1024 * 1024));

    Router::new()
        .merge(api)
        .route_service("/", ServeFile::new(format!("{web}/index.html")))
        .route_service("/privacy", ServeFile::new(format!("{web}/privacy.html")))
        .route_service(
            "/changelog",
            ServeFile::new(format!("{web}/changelog.html")),
        )
        .route_service("/ru", ServeFile::new(format!("{web}/ru/index.html")))
        .route_service("/ru/", ServeFile::new(format!("{web}/ru/index.html")))
        .route_service(
            "/ru/privacy",
            ServeFile::new(format!("{web}/ru/privacy.html")),
        )
        .route_service(
            "/ru/changelog",
            ServeFile::new(format!("{web}/ru/changelog.html")),
        )
        .fallback_service(ServeDir::new(web))
        .layer(CompressionLayer::new().gzip(true).br(true).zstd(true))
        .layer(CorsLayer::permissive())
        .layer(TraceLayer::new_for_http())
        .with_state(state)
}
