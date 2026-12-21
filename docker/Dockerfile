# GCC trunk (weekly snapshot, pinned) for C++26 reflection: g++ -std=c++26 -freflection
# Upstream clang trunk was checked on 2026-12-19 (24.0.0 nightly): only `^^type`
# parses (cc1-only flag), no splicers and no <meta> in libc++, so it is unusable here.
FROM debian:trixie-slim AS build
ARG GCC_SNAPSHOT=17-20261220
ARG JOBS=6
RUN apt-get update && apt-get install -y --no-install-recommends \
      ca-certificates wget xz-utils build-essential flex bison \
      libgmp-dev libmpfr-dev libmpc-dev libisl-dev zlib1g-dev \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
RUN wget -q https://gcc.gnu.org/pub/gcc/snapshots/${GCC_SNAPSHOT}/gcc-${GCC_SNAPSHOT}.tar.xz \
 && tar xf gcc-${GCC_SNAPSHOT}.tar.xz && rm gcc-${GCC_SNAPSHOT}.tar.xz
RUN mkdir build && cd build \
 && ../gcc-${GCC_SNAPSHOT}/configure --prefix=/opt/gcc-trunk \
      --enable-languages=c,c++ --disable-bootstrap --disable-multilib \
      --disable-nls --disable-libsanitizer --disable-libgomp --disable-libvtv \
      --enable-checking=release --with-system-zlib \
 && make -j${JOBS} && make install-strip \
 && rm -rf /src/build

FROM debian:trixie-slim
ARG GCC_SNAPSHOT=17-20261220
RUN apt-get update && apt-get install -y --no-install-recommends \
      binutils libc6-dev libgmp10 libmpfr6 libmpc3 libisl23 zlib1g make time \
 && rm -rf /var/lib/apt/lists/*
COPY --from=build /opt/gcc-trunk /opt/gcc-trunk
ENV PATH=/opt/gcc-trunk/bin:$PATH \
    LD_LIBRARY_PATH=/opt/gcc-trunk/lib64:/opt/gcc-trunk/lib \
    GCC_SNAPSHOT=${GCC_SNAPSHOT}
WORKDIR /work
