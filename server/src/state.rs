use sqlx::PgPool;
use tokio::sync::broadcast;

#[derive(Clone)]
pub struct AppState {
    pub pool: PgPool,
    pub invite_code: Option<String>,
    pub admin_password: String,
    pub live: broadcast::Sender<LiveEvent>,
    pub web_dir: String,
}

#[derive(Clone, Debug)]
pub struct LiveEvent {
    pub user_id: uuid::Uuid,
    pub kind: String,
    pub chat_id: Option<uuid::Uuid>,
    pub from_user: Option<uuid::Uuid>,
}
