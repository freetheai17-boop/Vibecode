import { createHash, randomBytes, randomUUID } from "node:crypto";
import argon2 from "argon2";
import { sql, tx } from "./db.mjs";
import { allStr, decode, encoder, flag, has, num, raw, str } from "./proto.mjs";

const CHUNK = 512 * 1024;
const MAX_FILE = 10 * 1024 * 1024;
const MAX_USER_BYTES = 200 * 1024 * 1024;
const PROTO = "application/x-protobuf";

class ApiError extends Error {
  constructor(status, code, message) {
    super(message);
    this.status = status;
    this.code = code;
  }
}

function fail(status, code, message) {
  throw new ApiError(status, code, message);
}

function protoResponse(buf, status = 200, extra = {}) {
  return new Response(buf, {
    status,
    headers: { "content-type": PROTO, ...extra },
  });
}

function errorResponse(error) {
  const status = error.status || 500;
  const code = error.code || "internal";
  const message = error.status ? error.message : "Something went wrong.";
  const out = encoder();
  out.str(1, code);
  out.str(2, message);
  return protoResponse(out.finish(), status);
}

function hashToken(token) {
  return createHash("sha256").update(token).digest("hex");
}

function newToken() {
  return randomBytes(32).toString("hex");
}

function ms(value) {
  return value ? new Date(value).getTime() : 0;
}

function userBuf(row) {
  const out = encoder();
  out.str(1, row.id);
  out.str(2, row.username);
  out.str(3, row.display_name);
  out.str(4, row.bio || "");
  out.int(5, ms(row.last_seen_at));
  out.bool(6, Date.now() - ms(row.last_seen_at) < 120000);
  out.str(7, row.last_seen_privacy || "contacts");
  return out.finish();
}

function sessionBuf(row, current) {
  const out = encoder();
  out.str(1, row.id);
  out.str(2, row.device_name);
  out.int(3, ms(row.created_at));
  out.int(4, ms(row.last_seen_at));
  out.bool(5, current);
  return out.finish();
}

async function rateLimit(key, max, windowSecs) {
  const rows = await sql(
    `INSERT INTO rate_limits(key, window_start, count) VALUES ($1, now(), 1)
     ON CONFLICT (key) DO UPDATE SET
       count = CASE WHEN rate_limits.window_start < now() - ($2 || ' seconds')::interval THEN 1 ELSE rate_limits.count + 1 END,
       window_start = CASE WHEN rate_limits.window_start < now() - ($2 || ' seconds')::interval THEN now() ELSE rate_limits.window_start END
     RETURNING count`,
    [key, String(windowSecs)],
  );
  if (rows[0].count > max) fail(429, "rate_limited", "Too many attempts. Wait and try again.");
}

async function authUser(request) {
  const header = request.headers.get("authorization") || "";
  const token = header.startsWith("Bearer ") ? header.slice(7) : "";
  if (!token) fail(401, "unauthorized", "Sign in again.");
  const rows = await sql(
    `SELECT user_id, id FROM sessions
     WHERE access_hash = $1 AND revoked_at IS NULL
       AND access_expires_at > now() AND expires_at > now()`,
    [hashToken(token)],
  );
  if (!rows[0]) fail(401, "unauthorized", "Sign in again.");
  await sql("UPDATE sessions SET last_seen_at = now() WHERE id = $1", [rows[0].id]);
  await sql("UPDATE users SET last_seen_at = now() WHERE id = $1", [rows[0].user_id]);
  return { userId: rows[0].user_id, sessionId: rows[0].id, token };
}

async function loadUser(id) {
  const rows = await sql(
    `SELECT id, username, display_name, bio, last_seen_at, last_seen_privacy
     FROM users WHERE id = $1 AND deleted_at IS NULL`,
    [id],
  );
  if (!rows[0]) fail(404, "not_found", "Not found.");
  return rows[0];
}

async function memberRole(chatId, userId) {
  const rows = await sql("SELECT role FROM members WHERE chat_id = $1 AND user_id = $2", [chatId, userId]);
  if (!rows[0]) fail(403, "forbidden", "You cannot do that.");
  return rows[0].role;
}

async function issueSession(user, deviceName) {
  const access = newToken();
  const refresh = newToken();
  const rows = await sql(
    `INSERT INTO sessions(user_id, refresh_hash, access_hash, access_expires_at, device_name, expires_at)
     VALUES ($1,$2,$3, now() + interval '20 minutes', $4, now() + interval '30 days')
     RETURNING id, device_name, created_at, last_seen_at`,
    [user.id, hashToken(refresh), hashToken(access), deviceName || "Android"],
  );
  const out = encoder();
  out.str(1, access);
  out.str(2, refresh);
  out.int(3, Date.now() + 20 * 60 * 1000);
  out.msg(4, userBuf(user));
  out.msg(5, sessionBuf(rows[0], true));
  return out.finish();
}

const CHAT_SELECT = `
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
WHERE m.user_id = $1`;

function chatBuf(row) {
  const title = row.type === "direct" ? row.peer_name || row.title : row.type === "saved" ? "Saved Messages" : row.title;
  const out = encoder();
  out.str(1, row.id);
  out.str(2, row.type);
  out.str(3, title || "");
  out.str(4, row.photo_id || "");
  out.int(5, Number(row.last_seq));
  out.int(6, Number(row.last_read_seq));
  out.int(7, Math.max(0, Number(row.last_seq) - Number(row.last_read_seq)));
  out.bool(8, row.muted_until && new Date(row.muted_until) > new Date());
  out.bool(9, row.archived);
  out.bool(10, row.pinned);
  out.str(11, row.peer_id || "");
  out.str(12, row.last_text || "");
  out.int(13, ms(row.last_at));
  out.str(14, row.last_sender_name || "");
  out.int(15, Number(row.member_count));
  out.str(16, row.draft || "");
  out.str(17, row.role || "member");
  return out.finish();
}

async function chatFor(userId, chatId) {
  const rows = await sql(`${CHAT_SELECT} AND c.id = $2`, [userId, chatId]);
  if (!rows[0]) fail(404, "not_found", "Not found.");
  return rows[0];
}

async function fanout(query, userIds, kind, payload) {
  const ids = [...new Set(userIds)].sort();
  for (const id of ids) {
    const ptsRows = await query("UPDATE users SET pts = pts + 1 WHERE id = $1 RETURNING pts", [id]);
    await query("INSERT INTO updates(user_id, pts, type, payload) VALUES ($1,$2,$3,$4)", [
      id,
      ptsRows[0].pts,
      kind,
      payload,
    ]);
    await query("INSERT INTO live_signals(user_id, kind) VALUES ($1, 'sync')", [id]);
  }
}

async function messageBuf(row, viewerId) {
  const reactions = await sql("SELECT emoji, user_id FROM reactions WHERE message_id = $1", [row.id]);
  const readRows = await sql(
    `SELECT 1 FROM members WHERE chat_id = $1 AND user_id <> $2 AND last_read_seq >= $3 LIMIT 1`,
    [row.chat_id, row.sender_id, row.seq],
  );
  const out = encoder();
  out.str(1, row.id);
  out.str(2, row.chat_id);
  out.int(3, Number(row.seq));
  out.str(4, row.sender_id);
  out.str(5, row.sender_name || "");
  out.str(6, row.client_msg_id);
  out.str(7, row.type);
  out.str(8, row.deleted_at ? "" : row.text || "");
  out.str(9, row.reply_to || "");
  out.str(10, row.forwarded_from || "");
  out.int(11, ms(row.created_at));
  out.int(12, ms(row.edited_at));
  out.int(13, ms(row.deleted_at));
  for (const reaction of reactions) {
    const item = encoder();
    item.str(1, reaction.emoji);
    item.str(2, reaction.user_id);
    out.msg(14, item.finish());
  }
  if (row.media_id && !row.deleted_at) {
    const media = encoder();
    media.str(1, row.media_id);
    media.str(2, row.mime || "");
    media.int(3, Number(row.size || 0));
    media.str(4, row.sha256 || "");
    media.int(5, Number(row.width || 0));
    media.int(6, Number(row.height || 0));
    media.int(7, Number(row.duration_ms || 0));
    out.msg(15, media.finish());
  }
  out.bool(16, row.pinned);
  out.str(17, readRows[0] ? "read" : "sent");
  void viewerId;
  return out.finish();
}

const MSG_SELECT = `
SELECT m.id, m.chat_id, m.seq, m.sender_id, u.display_name AS sender_name, m.client_msg_id,
       m.type, m.text, m.reply_to, m.forwarded_from, m.created_at, m.edited_at, m.deleted_at, m.pinned,
       md.id AS media_id, md.mime, md.size, md.sha256, md.width, md.height, md.duration_ms
FROM messages m
JOIN users u ON u.id = m.sender_id
LEFT JOIN media md ON md.id = m.media_id`;

async function loadMessage(id) {
  const rows = await sql(`${MSG_SELECT} WHERE m.id = $1`, [id]);
  if (!rows[0]) fail(404, "not_found", "Not found.");
  return rows[0];
}

async function requireOwnedMedia(userId, mediaId) {
  const rows = await sql("SELECT owner_id FROM media WHERE id = $1 AND finished", [mediaId]);
  if (!rows[0]) fail(404, "not_found", "Not found.");
  if (rows[0].owner_id !== userId) fail(403, "forbidden", "You cannot do that.");
}

async function requireMediaAccess(userId, mediaId) {
  const rows = await sql(
    `SELECT 1 FROM media md
     WHERE md.id = $1 AND md.finished AND (
       md.owner_id = $2 OR EXISTS (
         SELECT 1 FROM messages m JOIN members mb ON mb.chat_id = m.chat_id
         WHERE m.media_id = md.id AND mb.user_id = $2 AND m.deleted_at IS NULL
       )
     )`,
    [mediaId, userId],
  );
  if (!rows[0]) fail(403, "forbidden", "You cannot do that.");
}

async function insertMessage(userId, chatId, req, forwardedFrom) {
  const existing = await sql(`${MSG_SELECT} WHERE m.sender_id = $1 AND m.client_msg_id = $2`, [
    userId,
    req.clientMsgId,
  ]);
  if (existing[0]) return messageBuf(existing[0], userId);
  const chat = await sql("SELECT type FROM chats WHERE id = $1", [chatId]);
  if (!chat[0]) fail(404, "not_found", "Not found.");
  const role = await memberRole(chatId, userId);
  if (chat[0].type === "channel" && role !== "owner" && role !== "admin") {
    fail(403, "forbidden", "You cannot do that.");
  }
  let mediaId = null;
  if (req.mediaId) {
    if (forwardedFrom) await requireMediaAccess(userId, req.mediaId);
    else await requireOwnedMedia(userId, req.mediaId);
    mediaId = req.mediaId;
  }
  const msgId = await tx(async (query) => {
    const seqRows = await query("UPDATE chats SET last_seq = last_seq + 1 WHERE id = $1 RETURNING last_seq", [chatId]);
    const inserted = await query(
      `INSERT INTO messages(chat_id, seq, sender_id, client_msg_id, type, text, media_id, reply_to, forwarded_from)
       VALUES ($1,$2,$3,$4,$5,$6,$7,$8,$9) RETURNING id`,
      [
        chatId,
        seqRows[0].last_seq,
        userId,
        req.clientMsgId,
        req.type || "text",
        req.text || "",
        mediaId,
        req.replyTo || null,
        forwardedFrom,
      ],
    );
    const members = await query("SELECT user_id FROM members WHERE chat_id = $1", [chatId]);
    await fanout(
      query,
      members.map((row) => row.user_id),
      "message",
      Buffer.from(inserted[0].id),
    );
    return inserted[0].id;
  });
  return messageBuf(await loadMessage(msgId), userId);
}

function clientIp(request) {
  return request.headers.get("x-forwarded-for") || "local";
}

async function readBody(request) {
  return Buffer.from(await request.arrayBuffer());
}

export async function handle(request, parts) {
  try {
    const method = request.method;
    const url = new URL(request.url);
    const path = "/" + parts.join("/");
    if (method === "GET" && (path === "/health" || path === "/")) {
      const out = encoder();
      out.str(1, "ok");
      out.int(2, Date.now());
      return protoResponse(out.finish());
    }

    if (method === "POST" && path === "/auth/register") {
      await rateLimit(`reg:${clientIp(request)}`, 8, 3600);
      const fields = decode(await readBody(request));
      const username = str(fields, 1).trim().toLowerCase();
      const displayName = str(fields, 2).trim();
      const password = str(fields, 3);
      if (!/^[a-z0-9_]{3,32}$/.test(username)) fail(400, "bad_username", "Use 3 to 32 latin letters, digits or _.");
      if (!displayName || displayName.length > 64) fail(400, "bad_name", "Enter a name.");
      if (password.length < 8) fail(400, "bad_password", "Use at least 8 characters.");
      const invite = process.env.INVITE_CODE?.trim();
      if (invite && str(fields, 4) !== invite) fail(403, "forbidden", "You cannot do that.");
      const hash = await argon2.hash(password, { type: argon2.argon2id });
      const userId = await tx(async (query) => {
        try {
          const user = await query(
            "INSERT INTO users(username, display_name, password_hash) VALUES ($1,$2,$3) RETURNING id",
            [username, displayName, hash],
          );
          const chat = await query(
            "INSERT INTO chats(type, title, created_by) VALUES ('saved', 'Saved Messages', $1) RETURNING id",
            [user[0].id],
          );
          await query("INSERT INTO members(chat_id, user_id, role) VALUES ($1,$2,'owner')", [chat[0].id, user[0].id]);
          return user[0].id;
        } catch (error) {
          if (error.code === "23505") fail(409, "username_taken", "That username is taken.");
          throw error;
        }
      });
      return protoResponse(await issueSession(await loadUser(userId), str(fields, 5)));
    }

    if (method === "POST" && path === "/auth/login") {
      await rateLimit(`login:${clientIp(request)}`, 12, 900);
      const fields = decode(await readBody(request));
      const rows = await sql(
        "SELECT id, password_hash FROM users WHERE username = $1 AND deleted_at IS NULL",
        [str(fields, 1).trim().toLowerCase()],
      );
      if (!rows[0] || !(await argon2.verify(rows[0].password_hash, str(fields, 2)))) {
        fail(401, "bad_credentials", "Wrong username or password.");
      }
      return protoResponse(await issueSession(await loadUser(rows[0].id), str(fields, 3)));
    }

    if (method === "POST" && path === "/auth/refresh") {
      const fields = decode(await readBody(request));
      const rows = await sql(
        `SELECT id, user_id FROM sessions
         WHERE refresh_hash = $1 AND revoked_at IS NULL AND expires_at > now()`,
        [hashToken(str(fields, 1))],
      );
      if (!rows[0]) fail(401, "unauthorized", "Sign in again.");
      await sql("UPDATE sessions SET revoked_at = now() WHERE id = $1", [rows[0].id]);
      return protoResponse(await issueSession(await loadUser(rows[0].user_id), "Android"));
    }

    const user = await authUser(request);

    if (method === "POST" && path === "/auth/logout") {
      await sql("UPDATE sessions SET revoked_at = now() WHERE id = $1", [user.sessionId]);
      return protoResponse(encoder().finish());
    }
    if (method === "GET" && path === "/auth/sessions") {
      const rows = await sql(
        `SELECT id, device_name, created_at, last_seen_at FROM sessions
         WHERE user_id = $1 AND revoked_at IS NULL AND expires_at > now()
         ORDER BY last_seen_at DESC`,
        [user.userId],
      );
      const out = encoder();
      for (const row of rows) out.msg(1, sessionBuf(row, row.id === user.sessionId));
      return protoResponse(out.finish());
    }
    if (method === "DELETE" && parts[0] === "auth" && parts[1] === "sessions" && parts[2]) {
      await sql("UPDATE sessions SET revoked_at = now() WHERE id = $1 AND user_id = $2", [parts[2], user.userId]);
      return protoResponse(encoder().finish());
    }
    if (method === "GET" && path === "/users/me") {
      return protoResponse(userBuf(await loadUser(user.userId)));
    }
    if (method === "PATCH" && path === "/users/me") {
      const fields = decode(await readBody(request));
      if (str(fields, 1)) await sql("UPDATE users SET display_name = $1 WHERE id = $2", [str(fields, 1), user.userId]);
      if (has(fields, 2)) await sql("UPDATE users SET bio = $1 WHERE id = $2", [str(fields, 2), user.userId]);
      if (["everyone", "contacts", "nobody"].includes(str(fields, 3))) {
        await sql("UPDATE users SET last_seen_privacy = $1 WHERE id = $2", [str(fields, 3), user.userId]);
      }
      return protoResponse(userBuf(await loadUser(user.userId)));
    }
    if (method === "DELETE" && path === "/users/me") {
      await sql(
        "UPDATE users SET deleted_at = now(), username = username || '_deleted_' || id::text WHERE id = $1",
        [user.userId],
      );
      await sql("UPDATE sessions SET revoked_at = now() WHERE user_id = $1", [user.userId]);
      return protoResponse(encoder().finish());
    }
    if (method === "GET" && path === "/users/search") {
      const q = (url.searchParams.get("q") || "").trim();
      const rows = await sql(
        `SELECT id, username, display_name, bio, last_seen_at, last_seen_privacy
         FROM users
         WHERE deleted_at IS NULL AND id <> $1 AND (username ILIKE $2 OR display_name ILIKE $2)
         ORDER BY username LIMIT 20`,
        [user.userId, `%${q}%`],
      );
      const out = encoder();
      for (const row of rows) out.msg(1, userBuf(row));
      return protoResponse(out.finish());
    }
    if (method === "GET" && parts[0] === "users" && parts[1] && !parts[2]) {
      return protoResponse(userBuf(await loadUser(parts[1])));
    }
    if (parts[0] === "users" && parts[2] === "block") {
      if (method === "POST") {
        await sql("INSERT INTO blocks(user_id, blocked_id) VALUES ($1,$2) ON CONFLICT DO NOTHING", [user.userId, parts[1]]);
      } else if (method === "DELETE") {
        await sql("DELETE FROM blocks WHERE user_id = $1 AND blocked_id = $2", [user.userId, parts[1]]);
      }
      return protoResponse(encoder().finish());
    }
    if (method === "POST" && parts[0] === "users" && parts[2] === "report") {
      const fields = decode(await readBody(request));
      await sql("INSERT INTO reports(reporter_id, target_id, reason) VALUES ($1,$2,$3)", [
        user.userId,
        parts[1],
        str(fields, 1) || "abuse",
      ]);
      return protoResponse(encoder().finish());
    }
    if (method === "GET" && path === "/blocks") {
      const rows = await sql(
        `SELECT u.id, u.username, u.display_name, u.bio, u.last_seen_at, u.last_seen_privacy
         FROM blocks b JOIN users u ON u.id = b.blocked_id WHERE b.user_id = $1`,
        [user.userId],
      );
      const out = encoder();
      for (const row of rows) out.msg(1, userBuf(row));
      return protoResponse(out.finish());
    }
    if (method === "GET" && path === "/chats") {
      const rows = await sql(`${CHAT_SELECT} ORDER BY m.pinned DESC, lm.created_at DESC NULLS LAST`, [user.userId]);
      const out = encoder();
      for (const row of rows) out.msg(1, chatBuf(row));
      return protoResponse(out.finish());
    }
    if (method === "POST" && path === "/chats") {
      const fields = decode(await readBody(request));
      const type = str(fields, 1) || "direct";
      if (type === "direct") {
        const peer = str(fields, 4);
        if (!peer || peer === user.userId) fail(400, "bad_chat", "Pick a person.");
        const blocked = await sql(
          "SELECT 1 FROM blocks WHERE (user_id = $1 AND blocked_id = $2) OR (user_id = $2 AND blocked_id = $1)",
          [user.userId, peer],
        );
        if (blocked[0]) fail(403, "forbidden", "You cannot do that.");
        const lo = user.userId < peer ? user.userId : peer;
        const hi = user.userId < peer ? peer : user.userId;
        const existing = await sql("SELECT chat_id FROM direct_pairs WHERE user_lo = $1 AND user_hi = $2", [lo, hi]);
        if (existing[0]) return protoResponse(chatBuf(await chatFor(user.userId, existing[0].chat_id)));
        const chatId = await tx(async (query) => {
          const chat = await query("INSERT INTO chats(type, title, created_by) VALUES ('direct', '', $1) RETURNING id", [
            user.userId,
          ]);
          await query("INSERT INTO direct_pairs(user_lo, user_hi, chat_id) VALUES ($1,$2,$3)", [lo, hi, chat[0].id]);
          await query("INSERT INTO members(chat_id, user_id, role) VALUES ($1,$2,'member'), ($1,$3,'member')", [
            chat[0].id,
            user.userId,
            peer,
          ]);
          return chat[0].id;
        });
        return protoResponse(chatBuf(await chatFor(user.userId, chatId)));
      }
      if (type !== "group" && type !== "channel") fail(400, "bad_chat", "Pick a chat type.");
      const title = str(fields, 2).trim();
      if (!title) fail(400, "bad_name", "Enter a name.");
      const members = allStr(fields, 3).filter((id) => id && id !== user.userId);
      const limit = type === "group" ? 200 : 1000;
      if (members.length + 1 > limit) fail(400, "too_many", "That chat is full.");
      const chatId = await tx(async (query) => {
        const chat = await query("INSERT INTO chats(type, title, created_by) VALUES ($1,$2,$3) RETURNING id", [
          type,
          title,
          user.userId,
        ]);
        await query("INSERT INTO members(chat_id, user_id, role) VALUES ($1,$2,'owner')", [chat[0].id, user.userId]);
        for (const id of members) {
          await query("INSERT INTO members(chat_id, user_id, role) VALUES ($1,$2,'member') ON CONFLICT DO NOTHING", [
            chat[0].id,
            id,
          ]);
        }
        return chat[0].id;
      });
      return protoResponse(chatBuf(await chatFor(user.userId, chatId)));
    }
    if (parts[0] === "chats" && parts[1] && method === "GET" && !parts[2]) {
      return protoResponse(chatBuf(await chatFor(user.userId, parts[1])));
    }
    if (parts[0] === "chats" && parts[1] && method === "PATCH" && !parts[2]) {
      await memberRole(parts[1], user.userId);
      const fields = decode(await readBody(request));
      if (str(fields, 1)) await sql("UPDATE chats SET title = $1 WHERE id = $2", [str(fields, 1), parts[1]]);
      if (has(fields, 3)) await sql("UPDATE members SET archived = $1 WHERE chat_id = $2 AND user_id = $3", [flag(fields, 3), parts[1], user.userId]);
      if (has(fields, 4)) await sql("UPDATE members SET pinned = $1 WHERE chat_id = $2 AND user_id = $3", [flag(fields, 4), parts[1], user.userId]);
      if (has(fields, 6)) await sql("UPDATE members SET draft = $1 WHERE chat_id = $2 AND user_id = $3", [str(fields, 6), parts[1], user.userId]);
      if (has(fields, 2)) {
        await sql(
          `UPDATE members SET muted_until = CASE WHEN $1 THEN now() + interval '365 days' ELSE NULL END
           WHERE chat_id = $2 AND user_id = $3`,
          [flag(fields, 2), parts[1], user.userId],
        );
      } else if (num(fields, 5) > 0) {
        await sql("UPDATE members SET muted_until = to_timestamp($1 / 1000.0) WHERE chat_id = $2 AND user_id = $3", [
          num(fields, 5),
          parts[1],
          user.userId,
        ]);
      }
      return protoResponse(chatBuf(await chatFor(user.userId, parts[1])));
    }
    if (parts[0] === "chats" && parts[2] === "members" && method === "GET" && !parts[3]) {
      await memberRole(parts[1], user.userId);
      const rows = await sql(
        `SELECT u.id, u.username, u.display_name, u.bio, u.last_seen_at, u.last_seen_privacy, m.role
         FROM members m JOIN users u ON u.id = m.user_id WHERE m.chat_id = $1 ORDER BY m.joined_at`,
        [parts[1]],
      );
      const out = encoder();
      for (const row of rows) {
        const item = encoder();
        item.msg(1, userBuf(row));
        item.str(2, row.role);
        out.msg(1, item.finish());
      }
      return protoResponse(out.finish());
    }
    if (parts[0] === "chats" && parts[2] === "leave" && method === "POST") {
      await memberRole(parts[1], user.userId);
      await sql("DELETE FROM members WHERE chat_id = $1 AND user_id = $2", [parts[1], user.userId]);
      return protoResponse(encoder().finish());
    }
    if (parts[0] === "chats" && parts[2] === "read" && method === "POST") {
      await memberRole(parts[1], user.userId);
      const fields = decode(await readBody(request));
      await sql("UPDATE members SET last_read_seq = GREATEST(last_read_seq, $1) WHERE chat_id = $2 AND user_id = $3", [
        num(fields, 1),
        parts[1],
        user.userId,
      ]);
      return protoResponse(encoder().finish());
    }
    if (parts[0] === "chats" && parts[2] === "typing" && method === "POST") {
      await memberRole(parts[1], user.userId);
      return protoResponse(encoder().finish());
    }
    if (parts[0] === "chats" && parts[2] === "messages" && method === "GET" && !parts[3]) {
      await memberRole(parts[1], user.userId);
      const before = Number(url.searchParams.get("before_seq") || 0);
      const rows = await sql(
        `${MSG_SELECT}
         WHERE m.chat_id = $1 AND ($2 = 0 OR m.seq < $2)
           AND NOT EXISTS (SELECT 1 FROM hidden_messages h WHERE h.user_id = $3 AND h.message_id = m.id)
         ORDER BY m.seq DESC LIMIT 50`,
        [parts[1], before, user.userId],
      );
      const out = encoder();
      for (const row of rows.reverse()) out.msg(1, await messageBuf(row, user.userId));
      out.bool(2, rows.length === 50);
      return protoResponse(out.finish());
    }
    if (parts[0] === "chats" && parts[2] === "messages" && method === "POST" && !parts[3]) {
      await rateLimit(`send:${user.userId}`, 60, 60);
      const fields = decode(await readBody(request));
      const clientMsgId = str(fields, 1);
      if (!clientMsgId) fail(400, "bad_id", "Missing message id.");
      if (str(fields, 3).length > 8000) fail(400, "too_long", "Message is too long.");
      return protoResponse(
        await insertMessage(
          user.userId,
          parts[1],
          {
            clientMsgId,
            type: str(fields, 2),
            text: str(fields, 3),
            replyTo: str(fields, 4),
            mediaId: str(fields, 5),
          },
          null,
        ),
      );
    }
    if (parts[0] === "chats" && parts[2] === "messages" && parts[3] && method === "PATCH" && !parts[4]) {
      await memberRole(parts[1], user.userId);
      const fields = decode(await readBody(request));
      await sql(
        `UPDATE messages SET text = $1, edited_at = now()
         WHERE id = $2 AND chat_id = $3 AND sender_id = $4 AND deleted_at IS NULL`,
        [str(fields, 1), parts[3], parts[1], user.userId],
      );
      const owned = await sql(
        "SELECT 1 FROM messages WHERE id = $1 AND chat_id = $2 AND sender_id = $3 AND deleted_at IS NULL",
        [parts[3], parts[1], user.userId],
      );
      if (!owned[0]) fail(403, "forbidden", "You cannot do that.");
      return protoResponse(await messageBuf(await loadMessage(parts[3]), user.userId));
    }
    if (parts[0] === "chats" && parts[2] === "messages" && parts[3] && method === "DELETE" && !parts[4]) {
      const role = await memberRole(parts[1], user.userId);
      const fields = decode(await readBody(request));
      if (flag(fields, 1)) {
        const msg = await loadMessage(parts[3]);
        if (msg.sender_id !== user.userId && role !== "owner" && role !== "admin") fail(403, "forbidden", "You cannot do that.");
        await sql("UPDATE messages SET deleted_at = now(), text = '' WHERE id = $1", [parts[3]]);
      } else {
        await sql("INSERT INTO hidden_messages(user_id, message_id) VALUES ($1,$2) ON CONFLICT DO NOTHING", [
          user.userId,
          parts[3],
        ]);
      }
      return protoResponse(encoder().finish());
    }
    if (parts[0] === "chats" && parts[4] === "forward" && method === "POST") {
      await memberRole(parts[1], user.userId);
      const fields = decode(await readBody(request));
      const to = str(fields, 1);
      await memberRole(to, user.userId);
      const src = await loadMessage(parts[3]);
      if (src.chat_id !== parts[1] || src.deleted_at) fail(404, "not_found", "Not found.");
      return protoResponse(
        await insertMessage(
          user.userId,
          to,
          {
            clientMsgId: str(fields, 2) || randomUUID(),
            type: src.type,
            text: src.text,
            replyTo: "",
            mediaId: src.media_id || "",
          },
          parts[3],
        ),
      );
    }
    if (parts[0] === "chats" && parts[4] === "react" && method === "POST") {
      await memberRole(parts[1], user.userId);
      const fields = decode(await readBody(request));
      if (!str(fields, 1)) await sql("DELETE FROM reactions WHERE message_id = $1 AND user_id = $2", [parts[3], user.userId]);
      else {
        await sql(
          `INSERT INTO reactions(message_id, user_id, emoji) VALUES ($1,$2,$3)
           ON CONFLICT (message_id, user_id) DO UPDATE SET emoji = EXCLUDED.emoji`,
          [parts[3], user.userId, str(fields, 1)],
        );
      }
      return protoResponse(encoder().finish());
    }
    if (parts[0] === "chats" && parts[4] === "pin" && method === "POST") {
      const role = await memberRole(parts[1], user.userId);
      const chat = await sql("SELECT type FROM chats WHERE id = $1", [parts[1]]);
      if (chat[0]?.type !== "direct" && chat[0]?.type !== "saved" && role !== "owner" && role !== "admin") {
        fail(403, "forbidden", "You cannot do that.");
      }
      await sql("UPDATE messages SET pinned = NOT pinned WHERE id = $1 AND chat_id = $2", [parts[3], parts[1]]);
      return protoResponse(encoder().finish());
    }
    if (method === "POST" && path === "/media/begin") {
      await rateLimit(`upload:${user.userId}`, 30, 60);
      const fields = decode(await readBody(request));
      const size = num(fields, 2);
      if (size <= 0 || size > MAX_FILE) fail(400, "too_big", "File is too large.");
      const used = await sql("SELECT COALESCE(SUM(size),0)::bigint AS used FROM media WHERE owner_id = $1", [user.userId]);
      if (Number(used[0].used) + size > MAX_USER_BYTES) fail(400, "quota", "Storage limit reached.");
      const existing = await sql(
        "SELECT id FROM media WHERE owner_id = $1 AND sha256 = $2 AND finished LIMIT 1",
        [user.userId, str(fields, 3)],
      );
      const out = encoder();
      if (existing[0]) {
        out.str(1, existing[0].id);
        out.int(2, CHUNK);
        out.bool(3, true);
        return protoResponse(out.finish());
      }
      const created = await sql(
        `INSERT INTO media(owner_id, mime, size, sha256, width, height, duration_ms, placeholder)
         VALUES ($1,$2,$3,$4,$5,$6,$7,$8) RETURNING id`,
        [user.userId, str(fields, 1), size, str(fields, 3), num(fields, 4), num(fields, 5), num(fields, 6), raw(fields, 7)],
      );
      out.str(1, created[0].id);
      out.int(2, CHUNK);
      return protoResponse(out.finish());
    }
    if (parts[0] === "media" && parts[2] === "chunk" && method === "PUT") {
      const body = await readBody(request);
      const rows = await sql("SELECT owner_id, size, finished FROM media WHERE id = $1", [parts[1]]);
      if (!rows[0]) fail(404, "not_found", "Not found.");
      if (rows[0].owner_id !== user.userId) fail(403, "forbidden", "You cannot do that.");
      if (rows[0].finished) fail(400, "finished", "Upload is already finished.");
      const idx = Number(parts[3]);
      const maxIdx = Math.ceil(Number(rows[0].size) / CHUNK);
      if (!Number.isInteger(idx) || idx < 0 || idx >= maxIdx) fail(400, "bad_chunk", "Chunk is out of range.");
      if (!body.length || body.length > CHUNK) fail(400, "too_big", "Chunk is too large.");
      const stored = await sql(
        "SELECT COALESCE(SUM(octet_length(bytes)),0)::bigint AS stored FROM media_chunks WHERE media_id = $1",
        [parts[1]],
      );
      const previous = await sql(
        "SELECT COALESCE(octet_length(bytes),0)::bigint AS previous FROM media_chunks WHERE media_id = $1 AND idx = $2",
        [parts[1], idx],
      );
      if (Number(stored[0].stored) - Number(previous[0]?.previous || 0) + body.length > Number(rows[0].size)) {
        fail(400, "too_big", "Upload is larger than declared.");
      }
      await sql(
        `INSERT INTO media_chunks(media_id, idx, bytes) VALUES ($1,$2,$3)
         ON CONFLICT (media_id, idx) DO UPDATE SET bytes = EXCLUDED.bytes`,
        [parts[1], idx, body],
      );
      return protoResponse(encoder().finish());
    }
    if (parts[0] === "media" && parts[2] === "finish" && method === "POST") {
      const rows = await sql("SELECT owner_id, size, sha256 FROM media WHERE id = $1", [parts[1]]);
      if (!rows[0]) fail(404, "not_found", "Not found.");
      if (rows[0].owner_id !== user.userId) fail(403, "forbidden", "You cannot do that.");
      const chunks = await sql("SELECT idx, bytes FROM media_chunks WHERE media_id = $1 ORDER BY idx", [parts[1]]);
      const hash = createHash("sha256");
      let total = 0;
      chunks.forEach((chunk, index) => {
        if (Number(chunk.idx) !== index) fail(400, "missing_chunk", "Upload is incomplete.");
        hash.update(chunk.bytes);
        total += chunk.bytes.length;
      });
      if (total !== Number(rows[0].size)) fail(400, "size_mismatch", "Upload is incomplete.");
      if (hash.digest("hex") !== rows[0].sha256) fail(400, "checksum", "File checksum did not match.");
      await sql("UPDATE media SET finished = true WHERE id = $1", [parts[1]]);
      const out = encoder();
      out.str(1, parts[1]);
      out.int(3, Number(rows[0].size));
      out.str(4, rows[0].sha256);
      return protoResponse(out.finish());
    }
    if (parts[0] === "media" && parts[1] && method === "GET" && !parts[2]) {
      await requireMediaAccess(user.userId, parts[1]);
      const mime = await sql("SELECT mime FROM media WHERE id = $1", [parts[1]]);
      const chunks = await sql("SELECT bytes FROM media_chunks WHERE media_id = $1 ORDER BY idx", [parts[1]]);
      const data = Buffer.concat(chunks.map((chunk) => Buffer.from(chunk.bytes)));
      return new Response(data, { headers: { "content-type": mime[0]?.mime || "application/octet-stream" } });
    }
    if (method === "GET" && path === "/sync") {
      const after = Number(url.searchParams.get("after") || 0);
      const pts = await sql("SELECT pts FROM users WHERE id = $1", [user.userId]);
      const rows = await sql(
        "SELECT pts, type, payload, created_at FROM updates WHERE user_id = $1 AND pts > $2 ORDER BY pts LIMIT 200",
        [user.userId, after],
      );
      const out = encoder();
      out.int(1, Number(pts[0].pts));
      for (const row of rows) {
        const item = encoder();
        item.int(1, Number(row.pts));
        item.str(2, row.type);
        item.bytes(3, row.payload);
        item.int(4, ms(row.created_at));
        out.msg(2, item.finish());
      }
      return protoResponse(out.finish());
    }
    if (method === "GET" && path === "/live/poll") {
      const timeout = Math.min(Number(url.searchParams.get("timeout_ms") || 20000) || 20000, 20000);
      const start = Number((await sql("SELECT pts FROM users WHERE id = $1", [user.userId]))[0].pts);
      const deadline = Date.now() + timeout;
      let kind = "idle";
      while (Date.now() < deadline) {
        const now = Number((await sql("SELECT pts FROM users WHERE id = $1", [user.userId]))[0].pts);
        if (now > start) {
          kind = "sync";
          break;
        }
        await new Promise((resolve) => setTimeout(resolve, 400));
      }
      const out = encoder();
      out.str(1, kind);
      return protoResponse(out.finish());
    }
    if (method === "GET" && path === "/search") {
      const q = (url.searchParams.get("q") || "").trim();
      const chats = await sql(
        `${CHAT_SELECT} AND (c.title ILIKE $2 OR peer.display_name ILIKE $2) LIMIT 20`,
        [user.userId, `%${q}%`],
      );
      const messages = await sql(
        `${MSG_SELECT}
         JOIN members mb ON mb.chat_id = m.chat_id AND mb.user_id = $1
         WHERE m.deleted_at IS NULL AND m.text ILIKE $2
         ORDER BY m.created_at DESC LIMIT 30`,
        [user.userId, `%${q}%`],
      );
      const out = encoder();
      for (const row of chats) out.msg(1, chatBuf(row));
      for (const row of messages) out.msg(2, await messageBuf(row, user.userId));
      return protoResponse(out.finish());
    }
    if (method === "GET" && path === "/folders") {
      const rows = await sql("SELECT id, title, chat_ids FROM folders WHERE user_id = $1 ORDER BY title", [user.userId]);
      const out = encoder();
      for (const row of rows) {
        const item = encoder();
        item.str(1, row.id);
        item.str(2, row.title);
        for (const id of row.chat_ids || []) item.str(3, id);
        out.msg(1, item.finish());
      }
      return protoResponse(out.finish());
    }
    if (method === "POST" && path === "/folders") {
      const fields = decode(await readBody(request));
      const ids = allStr(fields, 3);
      if (str(fields, 1)) {
        await sql("UPDATE folders SET title = $1, chat_ids = $2 WHERE id = $3 AND user_id = $4", [
          str(fields, 2),
          ids,
          str(fields, 1),
          user.userId,
        ]);
      } else {
        await sql("INSERT INTO folders(user_id, title, chat_ids) VALUES ($1,$2,$3)", [user.userId, str(fields, 2), ids]);
      }
      return protoResponse(encoder().finish());
    }
    if (parts[0] === "folders" && parts[1] && method === "DELETE") {
      await sql("DELETE FROM folders WHERE id = $1 AND user_id = $2", [parts[1], user.userId]);
      return protoResponse(encoder().finish());
    }
    if (method === "GET" && path === "/privacy") {
      const rows = await sql("SELECT last_seen_privacy, group_invite_privacy FROM users WHERE id = $1", [user.userId]);
      const out = encoder();
      out.str(1, rows[0].last_seen_privacy);
      out.str(2, rows[0].group_invite_privacy);
      return protoResponse(out.finish());
    }
    if (method === "PATCH" && path === "/privacy") {
      const fields = decode(await readBody(request));
      if (["everyone", "contacts", "nobody"].includes(str(fields, 1))) {
        await sql("UPDATE users SET last_seen_privacy = $1 WHERE id = $2", [str(fields, 1), user.userId]);
      }
      if (["everyone", "contacts", "nobody"].includes(str(fields, 2))) {
        await sql("UPDATE users SET group_invite_privacy = $1 WHERE id = $2", [str(fields, 2), user.userId]);
      }
      const rows = await sql("SELECT last_seen_privacy, group_invite_privacy FROM users WHERE id = $1", [user.userId]);
      const out = encoder();
      out.str(1, rows[0].last_seen_privacy);
      out.str(2, rows[0].group_invite_privacy);
      return protoResponse(out.finish());
    }
    fail(404, "not_found", "Not found.");
  } catch (error) {
    if (!(error instanceof ApiError)) console.error("api error", error?.message || error);
    return errorResponse(error instanceof ApiError ? error : new ApiError(500, "internal", "Something went wrong."));
  }
}

export function adminOk(request) {
  const password = process.env.ADMIN_PASSWORD || "";
  if (!password) return false;
  const header = request.headers.get("x-admin-password");
  const auth = request.headers.get("authorization") || "";
  const bearer = auth.startsWith("Bearer ") ? auth.slice(7) : auth;
  return header === password || bearer === password;
}

export async function adminReports(request) {
  if (!adminOk(request)) return errorResponse(new ApiError(401, "unauthorized", "Sign in again."));
  const rows = await sql(
    "SELECT id, reporter_id, target_id, reason, created_at FROM reports ORDER BY created_at DESC LIMIT 200",
  );
  const out = encoder();
  for (const row of rows) {
    const item = encoder();
    item.str(1, row.id);
    item.str(2, row.reporter_id);
    item.str(3, row.target_id);
    item.str(4, row.reason);
    item.int(5, ms(row.created_at));
    out.msg(1, item.finish());
  }
  return protoResponse(out.finish());
}
