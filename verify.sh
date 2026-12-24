#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"

echo "== server tests =="
export DATABASE_URL="${DATABASE_URL:-postgres://nanogram:nanogram@127.0.0.1:5432/nanogram}"
(cd "$root/rust-server" && cargo test --test api)

echo "== rustfmt =="
(cd "$root/rust-server" && cargo fmt --check)

echo "== clippy =="
(cd "$root/rust-server" && cargo clippy --all-targets -- -D warnings)

echo "== android assemble =="
(cd "$root/android" && ./gradlew :app:assembleDebug)

echo "== site size =="
bytes=$(du -sb "$root/web" | awk '{print $1}')
if [ "$bytes" -gt 153600 ]; then
  echo "web/ is $bytes bytes, over 150 KB" >&2
  exit 1
fi

echo "verify.sh passed"
