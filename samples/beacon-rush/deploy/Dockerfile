# The Beacon Rush dedicated server. Export the project first; see README.md.
FROM debian:bookworm-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates libfontconfig1 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --create-home --uid 10001 game

COPY server/ /game/
USER game
WORKDIR /game

# The game's port and the query port.
EXPOSE 7777/udp 7778/udp
ENTRYPOINT ["/game/beacon-rush.x86_64", "--headless", "--", "--server"]
