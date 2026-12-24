import { readdir, readFile } from "node:fs/promises";
import path from "node:path";
import { PGlite } from "@electric-sql/pglite";
import pg from "pg";

const databaseUrl = process.env.DATABASE_URL?.trim() ?? "";
const published = (process.env.CURSOR_APP_ID?.trim() ?? "") !== "";
const cache = globalThis;

function migrationsDir() {
  return path.join(process.cwd(), "migrations");
}

async function applyMigrations(query) {
  await query(
    "create table if not exists schema_migrations (name text primary key, applied_at timestamptz not null default now())",
  );
  const existing = await query("select to_regclass('public.users') as users");
  if (existing.rows[0]?.users) {
    await query(
      "insert into schema_migrations(name) values ($1) on conflict do nothing",
      ["20261225000001_init.sql"],
    );
  }
  const done = new Set((await query("select name from schema_migrations")).rows.map((row) => row.name));
  const files = (await readdir(migrationsDir()).catch(() => []))
    .filter((file) => file.endsWith(".sql"))
    .sort();
  for (const file of files) {
    if (done.has(file)) continue;
    const sql = await readFile(path.join(migrationsDir(), file), "utf8");
    await query(sql);
    await query("insert into schema_migrations(name) values ($1)", [file]);
  }
}

async function startLocal() {
  const db = new PGlite(process.env.NODE_ENV === "production" ? undefined : ".pglite");
  await applyMigrations((text, params) => db.query(text, params));
  return db;
}

export async function sql(text, params = []) {
  if (databaseUrl !== "") {
    cache.nanogramPool ??= new pg.Pool({ connectionString: databaseUrl, max: 5 });
    if (!cache.nanogramMigrated) {
      cache.nanogramMigrated = applyMigrations((q, p) => cache.nanogramPool.query(q, p));
    }
    await cache.nanogramMigrated;
    return (await cache.nanogramPool.query(text, params)).rows;
  }
  const building =
    process.env.npm_lifecycle_event === "build" || process.env.NEXT_PHASE === "phase-production-build";
  if (published && !building) {
    throw new Error("DATABASE_URL is not set");
  }
  cache.nanogramLocal ??= startLocal();
  const db = await cache.nanogramLocal;
  return (await db.query(text, params)).rows;
}

export async function tx(fn) {
  if (databaseUrl !== "") {
    cache.nanogramPool ??= new pg.Pool({ connectionString: databaseUrl, max: 5 });
    if (!cache.nanogramMigrated) {
      cache.nanogramMigrated = applyMigrations((q, p) => cache.nanogramPool.query(q, p));
    }
    await cache.nanogramMigrated;
    const client = await cache.nanogramPool.connect();
    try {
      await client.query("begin");
      const result = await fn(async (text, params = []) => (await client.query(text, params)).rows);
      await client.query("commit");
      return result;
    } catch (error) {
      await client.query("rollback");
      throw error;
    } finally {
      client.release();
    }
  }
  return fn(sql);
}
