FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive
ARG ARM_GCC_VERSION=13.3.rel1
ARG RENODE_VERSION=1.15.3
ARG ROBOT_VERSION=6.1

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    curl \
    xz-utils \
    git \
    make \
    cmake \
    ninja-build \
    gcc \
    g++ \
    lcov \
    cppcheck \
    clang-tidy \
    clang \
    python3 \
    python3-pip \
    python3-venv \
    libicu74 \
    libx11-6 \
    && rm -rf /var/lib/apt/lists/*

# Install pinned Arm GNU Toolchain
RUN curl -fsSL "https://developer.arm.com/-/media/Files/downloads/gnu/${ARM_GCC_VERSION}/binrel/arm-gnu-toolchain-${ARM_GCC_VERSION}-x86_64-arm-none-eabi.tar.xz" \
    -o /tmp/arm-gcc.tar.xz \
    && mkdir -p /opt/arm-gnu-toolchain \
    && tar -xf /tmp/arm-gcc.tar.xz -C /opt/arm-gnu-toolchain --strip-components=1 \
    && rm /tmp/arm-gcc.tar.xz

# Install pinned Renode (portable dotnet build, headless-ready)
RUN curl -fsSL "https://github.com/renode/renode/releases/download/v${RENODE_VERSION}/renode-${RENODE_VERSION}.linux-portable-dotnet.tar.gz" \
    -o /tmp/renode.tar.gz \
    && mkdir -p /opt/renode \
    && tar -xzf /tmp/renode.tar.gz -C /opt/renode --strip-components=1 \
    && rm /tmp/renode.tar.gz

# Install pinned Robot Framework and Renode test dependencies
RUN python3 -m pip install --no-cache-dir --break-system-packages --ignore-installed \
    robotframework==${ROBOT_VERSION} \
    psutil==6.1.0 \
    pyyaml==6.0.2 \
    requests==2.32.3

ENV PATH="/opt/arm-gnu-toolchain/bin:/opt/renode:${PATH}"

WORKDIR /workspace
