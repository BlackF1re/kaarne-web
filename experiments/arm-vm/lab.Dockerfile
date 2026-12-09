# Only the no-NIC CI guest may consume an experimental engine archive.
FROM kw-arm-guest
COPY *.tar.zst /tmp/kw-engine.tar.zst
RUN tar --zstd -xf /tmp/kw-engine.tar.zst -C / \
    && rm /tmp/kw-engine.tar.zst \
    && find /opt/kaarne-web-engine -mindepth 1 -maxdepth 1 -type d > /etc/kw-engine-lab \
    && test "$(wc -l </etc/kw-engine-lab)" = 1
