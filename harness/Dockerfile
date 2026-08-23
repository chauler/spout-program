FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build pkg-config ca-certificates \
        libglfw3-dev libglew-dev libglm-dev libfreetype-dev \
        libx11-dev xvfb x11-utils xdotool imagemagick \
        mesa-utils libgl1-mesa-dri \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY spout-program/ /src/
COPY harness/run.sh /harness/run.sh
RUN chmod +x /harness/run.sh

RUN cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j"$(nproc)"

CMD ["/harness/run.sh"]
