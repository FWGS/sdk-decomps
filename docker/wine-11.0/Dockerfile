# Minimal Wine, built from source for MSVC (headless, no X11/audio/
# OpenGL/Vulkan). Single tree: --enable-archs=x86_64,i386 (PE side
# via mingw-w64). Published to ghcr.io as wine-11.0.
ARG WINE_VERSION=11.0
FROM debian:trixie

ARG WINE_VERSION=11.0
ENV DEBIAN_FRONTEND=noninteractive

# Wine build deps + release-script tools (faketime, 7z, cabextract, python3, git).
RUN dpkg --add-architecture i386 \
    && apt-get update && apt-get install -y --no-install-recommends \
      ca-certificates curl gnupg xz-utils \
      build-essential flex bison pkg-config gcc-multilib g++-multilib \
      gcc-mingw-w64-x86-64 g++-mingw-w64-x86-64 gcc-mingw-w64-i686 g++-mingw-w64-i686 \
      faketime libfaketime p7zip-full cabextract python3 git \
    && rm -rf /var/lib/apt/lists/*

RUN curl -fsSL -o /tmp/wine-$WINE_VERSION.tar.xz \
      https://dl.winehq.org/wine/source/$WINE_VERSION/wine-$WINE_VERSION.tar.xz \
    && tar -xf /tmp/wine-$WINE_VERSION.tar.xz -C /tmp \
    && cd /tmp/wine-$WINE_VERSION \
    && ./configure --enable-archs=x86_64,i386 --prefix=/usr/local --disable-tests \
        --without-x --without-wayland --without-alsa --without-pulse --without-oss \
        --without-cups --without-dbus --without-fontconfig --without-freetype \
        --without-gettext --without-gnutls --without-gssapi --without-gstreamer \
        --without-udev --without-vulkan --without-opengl --without-sdl \
        --without-v4l2 --without-usb --without-pcap --without-sane \
        --without-gphoto --without-opencl --without-ffmpeg \
    && make -j"$(nproc)" \
    && make install \
    && rm -rf /tmp/wine-$WINE_VERSION /tmp/wine-$WINE_VERSION.tar.xz

# gh, for publishing GitHub Releases from the build container.
RUN curl -fsSL https://cli.github.com/packages/githubcli-archive-keyring.gpg \
      | dd of=/usr/share/keyrings/githubcli-archive-keyring.gpg 2>/dev/null \
    && echo "deb [signed-by=/usr/share/keyrings/githubcli-archive-keyring.gpg] https://cli.github.com/packages stable main" \
      > /etc/apt/sources.list.d/github-cli.list \
    && apt-get update && apt-get install -y --no-install-recommends gh \
    && rm -rf /var/lib/apt/lists/*