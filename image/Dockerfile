# The compiler and target use the same Debian suite. Docker runs this stage
# natively on ARM64 and via the host's binfmt handler on x86-64.
ARG APP_PLATFORM=linux/arm64
FROM --platform=${APP_PLATFORM} debian:trixie-slim AS application
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    build-essential cmake ninja-build pkg-config qt6-base-dev qt6-base-dev-tools \
    libgl1-mesa-dev libegl1-mesa-dev libsoapysdr-dev libfftw3-dev
WORKDIR /app
COPY CMakeLists.txt ./
COPY src/ src/
COPY assets/ assets/
ARG JOBS=4
RUN test "$(dpkg --print-architecture)" = arm64 && \
    cmake -S . -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release && \
    cmake --build /build --parallel "${JOBS}" --target duality_rf && \
    strip /build/src/duality_rf

FROM debian:trixie-slim AS generator
ARG IMAGE_GEN_REF=42aff1e6fc044f80e07d2666e162bbf9170bf5b2
WORKDIR /opt/rpi-image-gen
RUN export DEBIAN_FRONTEND=noninteractive && apt-get update && \
    apt-get install -y --no-install-recommends git ca-certificates && \
    git init -q && git fetch --depth 1 https://github.com/raspberrypi/rpi-image-gen.git "${IMAGE_GEN_REF}" && \
    git checkout -q --detach FETCH_HEAD && test "$(git rev-parse HEAD)" = "${IMAGE_GEN_REF}" && \
    ./install_deps.sh && rm -rf /var/lib/apt/lists/*
# Waveshare supplies the SPI panel and touch controller as one firmware overlay.
RUN curl -fsSL --retry 4 https://files.waveshare.com/wiki/common/Waveshare35b-v2.zip -o /tmp/lcd.zip && \
    unzip -p /tmp/lcd.zip waveshare35b-v2.dtbo > /opt/waveshare35b-v2.dtbo && \
    echo 'beb808ab6f35d9db9f729bc730fd1af889b450dad073a01675146229dea2f386  /opt/waveshare35b-v2.dtbo' | sha256sum -c -
COPY image/ /opt/duality/
COPY --from=application /build/src/duality_rf /opt/duality_rf
ENTRYPOINT ["/opt/duality/assemble.sh"]
