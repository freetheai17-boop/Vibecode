FROM rust:1.101-bookworm AS builder
WORKDIR /src/rust-server
RUN apt-get update && apt-get install -y --no-install-recommends protobuf-compiler pkg-config libssl-dev && rm -rf /var/lib/apt/lists/*
COPY contract /src/contract
COPY rust-server/Cargo.toml rust-server/Cargo.lock rust-server/build.rs ./
COPY rust-server/src ./src
COPY server/migrations /src/server/migrations
ENV SQLX_OFFLINE=true
RUN cargo build --release

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=builder /src/rust-server/target/release/nanogram-server /usr/local/bin/nanogram-server
COPY web /app/web
ENV WEB_DIR=/app/web
EXPOSE 8080
CMD ["nanogram-server"]
