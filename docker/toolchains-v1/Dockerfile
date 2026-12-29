# MSVC toolchains on the wine-11.0 image: setup-toolchain.sh
# downloads, verifies and unpacks them into /opt/toolchains.
ARG BASE=wine-11.0
FROM ${BASE}

COPY tools /opt/mods/tools
RUN DL=/opt/work/downloads VC_TOOLCHAINS=/opt/toolchains MODS=/opt/mods \
    WORK=/opt/work /opt/mods/tools/ci/setup-toolchain.sh \
    && rm -rf /opt/work