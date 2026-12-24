FROM dnawrkshp/ps2dev-libdl:latest

# Pin the library revisions used to validate the loader; override to upgrade.
ARG LIBRAC3_REF=1ac527df4340cefeb047c721f84e165d121eef7a
ARG LIBUYA_REF=03e2ea3f82680647ff5f26866430184397460e9e
ENV LIBRAC3_DIR=/opt/uya-mod-loader-deps/librac3 \
    LIBUYA_DIR=/opt/uya-mod-loader-deps/horizon-uya-patch/libuya
COPY docker-init.sh /usr/local/bin/uya-docker-init
RUN sh /usr/local/bin/uya-docker-init

WORKDIR /workspace
# Mount the repository here so generated modules and release files stay on host.
CMD ["make", "all"]
