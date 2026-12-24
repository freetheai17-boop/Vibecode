use nanogram_server::app;
use nanogram_server::pb;
use nanogram_server::state::AppState;
use prost::Message;
use sqlx::postgres::PgPoolOptions;
use tokio::sync::broadcast;
use uuid::Uuid;

async fn setup() -> (AppState, String) {
    let url = std::env::var("DATABASE_URL").expect("DATABASE_URL is required");
    let pool = PgPoolOptions::new()
        .max_connections(5)
        .connect(&url)
        .await
        .unwrap();
    sqlx::migrate!("../server/migrations").run(&pool).await.unwrap();
    sqlx::query("DELETE FROM rate_limits")
        .execute(&pool)
        .await
        .unwrap();
    let (live, _) = broadcast::channel(64);
    let state = AppState {
        pool,
        invite_code: None,
        admin_password: "test-admin".into(),
        live,
        web_dir: "../web".into(),
    };
    let listener = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
    let addr = listener.local_addr().unwrap();
    let app = app(state.clone());
    tokio::spawn(async move {
        axum::serve(listener, app).await.unwrap();
    });
    (state, format!("http://{addr}"))
}

fn client() -> reqwest::Client {
    reqwest::Client::new()
}

async fn post_pb<T: Message, R: Message + Default>(
    base: &str,
    path: &str,
    token: Option<&str>,
    body: &T,
) -> R {
    let mut req = client()
        .post(format!("{base}{path}"))
        .header("content-type", "application/x-protobuf")
        .body(body.encode_to_vec());
    if let Some(token) = token {
        req = req.bearer_auth(token);
    }
    let res = req.send().await.unwrap();
    assert!(res.status().is_success(), "{}", res.status());
    R::decode(res.bytes().await.unwrap().as_ref()).unwrap()
}

#[tokio::test]
async fn register_login_send_and_sync() {
    let (_state, base) = setup().await;
    let suffix = &Uuid::new_v4().to_string()[..8];
    let a: pb::AuthResponse = post_pb(
        &base,
        "/v1/auth/register",
        None,
        &pb::RegisterRequest {
            username: format!("anna_{suffix}"),
            display_name: "Anna Sokolova".into(),
            password: "password1".into(),
            invite_code: String::new(),
            device_name: "Pixel".into(),
        },
    )
    .await;
    let b: pb::AuthResponse = post_pb(
        &base,
        "/v1/auth/register",
        None,
        &pb::RegisterRequest {
            username: format!("ilya_{suffix}"),
            display_name: "Ilya Kim".into(),
            password: "password1".into(),
            invite_code: String::new(),
            device_name: "Pixel".into(),
        },
    )
    .await;

    let chat: pb::Chat = post_pb(
        &base,
        "/v1/chats",
        Some(&a.access_token),
        &pb::CreateChatRequest {
            r#type: "direct".into(),
            title: String::new(),
            member_ids: vec![],
            peer_id: b.user.as_ref().unwrap().id.clone(),
        },
    )
    .await;

    let msg: pb::Message = post_pb(
        &base,
        &format!("/v1/chats/{}/messages", chat.id),
        Some(&a.access_token),
        &pb::SendMessageRequest {
            client_msg_id: "c1".into(),
            r#type: "text".into(),
            text: "See you at seven".into(),
            reply_to: String::new(),
            media_id: String::new(),
        },
    )
    .await;
    assert_eq!(msg.seq, 1);

    let dup: pb::Message = post_pb(
        &base,
        &format!("/v1/chats/{}/messages", chat.id),
        Some(&a.access_token),
        &pb::SendMessageRequest {
            client_msg_id: "c1".into(),
            r#type: "text".into(),
            text: "See you at seven".into(),
            reply_to: String::new(),
            media_id: String::new(),
        },
    )
    .await;
    assert_eq!(dup.id, msg.id);

    let sync = client()
        .get(format!("{base}/v1/sync?after=0"))
        .bearer_auth(&b.access_token)
        .send()
        .await
        .unwrap();
    assert!(sync.status().is_success());
    let sync = pb::SyncResponse::decode(sync.bytes().await.unwrap().as_ref()).unwrap();
    assert!(!sync.updates.is_empty());
}

#[tokio::test]
async fn cannot_read_foreign_chat() {
    let (_state, base) = setup().await;
    let suffix = &Uuid::new_v4().to_string()[..8];
    let a: pb::AuthResponse = post_pb(
        &base,
        "/v1/auth/register",
        None,
        &pb::RegisterRequest {
            username: format!("one_{suffix}"),
            display_name: "One".into(),
            password: "password1".into(),
            invite_code: String::new(),
            device_name: "A".into(),
        },
    )
    .await;
    let b: pb::AuthResponse = post_pb(
        &base,
        "/v1/auth/register",
        None,
        &pb::RegisterRequest {
            username: format!("two_{suffix}"),
            display_name: "Two".into(),
            password: "password1".into(),
            invite_code: String::new(),
            device_name: "B".into(),
        },
    )
    .await;
    let c: pb::AuthResponse = post_pb(
        &base,
        "/v1/auth/register",
        None,
        &pb::RegisterRequest {
            username: format!("three_{suffix}"),
            display_name: "Three".into(),
            password: "password1".into(),
            invite_code: String::new(),
            device_name: "C".into(),
        },
    )
    .await;
    let chat: pb::Chat = post_pb(
        &base,
        "/v1/chats",
        Some(&a.access_token),
        &pb::CreateChatRequest {
            r#type: "direct".into(),
            peer_id: b.user.unwrap().id,
            title: String::new(),
            member_ids: vec![],
        },
    )
    .await;
    let res = client()
        .get(format!("{base}/v1/chats/{}/messages", chat.id))
        .bearer_auth(&c.access_token)
        .send()
        .await
        .unwrap();
    assert_eq!(res.status(), 403);
}

#[tokio::test]
async fn concurrent_sends_have_no_seq_gaps() {
    let (_state, base) = setup().await;
    let suffix = &Uuid::new_v4().to_string()[..8];
    let a: pb::AuthResponse = post_pb(
        &base,
        "/v1/auth/register",
        None,
        &pb::RegisterRequest {
            username: format!("gap_{suffix}"),
            display_name: "Gap".into(),
            password: "password1".into(),
            invite_code: String::new(),
            device_name: "A".into(),
        },
    )
    .await;
    let chat: pb::Chat = {
        let res = client()
            .get(format!("{base}/v1/chats"))
            .bearer_auth(&a.access_token)
            .send()
            .await
            .unwrap();
        let list = pb::ChatList::decode(res.bytes().await.unwrap().as_ref()).unwrap();
        list.chats
            .into_iter()
            .find(|c| c.r#type == "saved")
            .unwrap()
    };
    let mut handles = Vec::new();
    for i in 0..50 {
        let base = base.clone();
        let token = a.access_token.clone();
        let chat_id = chat.id.clone();
        handles.push(tokio::spawn(async move {
            post_pb::<_, pb::Message>(
                &base,
                &format!("/v1/chats/{chat_id}/messages"),
                Some(&token),
                &pb::SendMessageRequest {
                    client_msg_id: format!("m{i}"),
                    r#type: "text".into(),
                    text: format!("n{i}"),
                    reply_to: String::new(),
                    media_id: String::new(),
                },
            )
            .await
            .seq
        }));
    }
    let mut seqs = Vec::new();
    for h in handles {
        seqs.push(h.await.unwrap());
    }
    seqs.sort();
    assert_eq!(seqs, (1..=50).collect::<Vec<_>>());
}

#[tokio::test]
async fn mute_does_not_clear_archive() {
    let (_state, base) = setup().await;
    let suffix = &Uuid::new_v4().to_string()[..8];
    let a: pb::AuthResponse = post_pb(
        &base,
        "/v1/auth/register",
        None,
        &pb::RegisterRequest {
            username: format!("mute_{suffix}"),
            display_name: "Mute".into(),
            password: "password1".into(),
            invite_code: String::new(),
            device_name: "A".into(),
        },
    )
    .await;
    let chat: pb::Chat = {
        let res = client()
            .get(format!("{base}/v1/chats"))
            .bearer_auth(&a.access_token)
            .send()
            .await
            .unwrap();
        let list = pb::ChatList::decode(res.bytes().await.unwrap().as_ref()).unwrap();
        list.chats
            .into_iter()
            .find(|c| c.r#type == "saved")
            .unwrap()
    };
    let archive = pb::UpdateChatRequest {
        archived: Some(true),
        ..Default::default()
    };
    let archived: pb::Chat = {
        let res = client()
            .patch(format!("{base}/v1/chats/{}", chat.id))
            .bearer_auth(&a.access_token)
            .header("content-type", "application/x-protobuf")
            .body(archive.encode_to_vec())
            .send()
            .await
            .unwrap();
        assert!(res.status().is_success(), "{}", res.status());
        pb::Chat::decode(res.bytes().await.unwrap().as_ref()).unwrap()
    };
    assert!(archived.archived);
    let mute = pb::UpdateChatRequest {
        muted: Some(true),
        ..Default::default()
    };
    let muted: pb::Chat = {
        let res = client()
            .patch(format!("{base}/v1/chats/{}", chat.id))
            .bearer_auth(&a.access_token)
            .header("content-type", "application/x-protobuf")
            .body(mute.encode_to_vec())
            .send()
            .await
            .unwrap();
        assert!(res.status().is_success(), "{}", res.status());
        pb::Chat::decode(res.bytes().await.unwrap().as_ref()).unwrap()
    };
    assert!(muted.archived);
    assert!(muted.muted);
}

#[tokio::test]
async fn foreign_media_cannot_be_attached() {
    let (_state, base) = setup().await;
    let suffix = &Uuid::new_v4().to_string()[..8];
    let owner: pb::AuthResponse = post_pb(
        &base,
        "/v1/auth/register",
        None,
        &pb::RegisterRequest {
            username: format!("owner_{suffix}"),
            display_name: "Owner".into(),
            password: "password1".into(),
            invite_code: String::new(),
            device_name: "A".into(),
        },
    )
    .await;
    let other: pb::AuthResponse = post_pb(
        &base,
        "/v1/auth/register",
        None,
        &pb::RegisterRequest {
            username: format!("other_{suffix}"),
            display_name: "Other".into(),
            password: "password1".into(),
            invite_code: String::new(),
            device_name: "B".into(),
        },
    )
    .await;
    let bytes = b"nanogram-photo";
    let digest = {
        use sha2::Digest;
        hex::encode(sha2::Sha256::digest(bytes))
    };
    let begin_res = client()
        .post(format!("{base}/v1/media/begin"))
        .bearer_auth(&owner.access_token)
        .header("content-type", "application/x-protobuf")
        .body(
            pb::MediaBeginRequest {
                mime: "image/jpeg".into(),
                size: bytes.len() as i64,
                sha256: digest,
                width: 1,
                height: 1,
                duration_ms: 0,
                placeholder: vec![],
            }
            .encode_to_vec(),
        )
        .send()
        .await
        .unwrap();
    let begin_status = begin_res.status();
    let begin_body = begin_res.bytes().await.unwrap();
    assert!(
        begin_status.is_success(),
        "{begin_status} {}",
        String::from_utf8_lossy(&begin_body)
    );
    let begin = pb::MediaBeginResponse::decode(begin_body.as_ref()).unwrap();
    let put = client()
        .put(format!("{base}/v1/media/{}/chunk/0", begin.media_id))
        .bearer_auth(&owner.access_token)
        .body(bytes.to_vec())
        .send()
        .await
        .unwrap();
    assert!(put.status().is_success(), "{}", put.status());
    let finish = client()
        .post(format!("{base}/v1/media/{}/finish", begin.media_id))
        .bearer_auth(&owner.access_token)
        .send()
        .await
        .unwrap();
    assert!(finish.status().is_success(), "{}", finish.status());
    let chat: pb::Chat = {
        let res = client()
            .get(format!("{base}/v1/chats"))
            .bearer_auth(&other.access_token)
            .send()
            .await
            .unwrap();
        let list = pb::ChatList::decode(res.bytes().await.unwrap().as_ref()).unwrap();
        list.chats
            .into_iter()
            .find(|c| c.r#type == "saved")
            .unwrap()
    };
    let stolen = client()
        .post(format!("{base}/v1/chats/{}/messages", chat.id))
        .bearer_auth(&other.access_token)
        .header("content-type", "application/x-protobuf")
        .body(
            pb::SendMessageRequest {
                client_msg_id: "stolen".into(),
                r#type: "photo".into(),
                text: String::new(),
                reply_to: String::new(),
                media_id: begin.media_id.clone(),
            }
            .encode_to_vec(),
        )
        .send()
        .await
        .unwrap();
    assert_eq!(stolen.status(), reqwest::StatusCode::FORBIDDEN);
    let too_far = client()
        .put(format!("{base}/v1/media/{}/chunk/4", begin.media_id))
        .bearer_auth(&owner.access_token)
        .body(vec![1, 2, 3])
        .send()
        .await
        .unwrap();
    assert_eq!(too_far.status(), reqwest::StatusCode::BAD_REQUEST);
}
