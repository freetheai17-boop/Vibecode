use std::net::SocketAddr;

use nanogram_server::app;
use nanogram_server::state::AppState;
use sqlx::postgres::PgPoolOptions;
use tokio::sync::broadcast;
use tracing_subscriber::EnvFilter;

#[tokio::main]
async fn main() -> anyhow::Result<()> {
    tracing_subscriber::fmt()
        .with_env_filter(
            EnvFilter::from_default_env().add_directive("nanogram_server=info".parse()?),
        )
        .init();

    let database_url = std::env::var("DATABASE_URL")
        .unwrap_or_else(|_| "postgres://nanogram:nanogram@127.0.0.1:5432/nanogram".into());
    let pool = PgPoolOptions::new()
        .max_connections(10)
        .connect(&database_url)
        .await?;
    sqlx::migrate!("./migrations").run(&pool).await?;

    let (live, _) = broadcast::channel(1024);
    let web_dir = std::env::var("WEB_DIR").unwrap_or_else(|_| {
        let candidates = ["web", "../web", "/app/web"];
        candidates
            .iter()
            .find(|p| std::path::Path::new(p).join("index.html").exists())
            .unwrap_or(&"../web")
            .to_string()
    });
    let state = AppState {
        pool,
        invite_code: std::env::var("INVITE_CODE").ok().filter(|s| !s.is_empty()),
        admin_password: std::env::var("ADMIN_PASSWORD")
            .unwrap_or_else(|_| "change-me-admin".into()),
        live,
        web_dir,
    };
    let port: u16 = std::env::var("PORT")
        .ok()
        .and_then(|s| s.parse().ok())
        .unwrap_or(8080);
    let addr = SocketAddr::from(([0, 0, 0, 0], port));
    tracing::info!("listening on {addr}");
    let listener = tokio::net::TcpListener::bind(addr).await?;
    axum::serve(listener, app(state)).await?;
    Ok(())
}
