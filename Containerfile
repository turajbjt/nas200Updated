FROM docker.io/library/debian:bookworm-slim

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    bash \
    bc \
    binutils \
    bison \
    build-essential \
    bzip2 \
    ca-certificates \
    cpio \
    curl \
    diffutils \
    file \
    findutils \
    flex \
    gawk \
    git \
    gzip \
    libelf-dev \
    libncurses-dev \
    libssl-dev \
    locales \
    make \
    patch \
    perl \
    python3 \
    qemu-system-x86 \
    rsync \
    sed \
    squashfs-tools \
    tar \
    unzip \
    wget \
    xz-utils \
    && sed -i 's/^# *en_US.UTF-8/en_US.UTF-8/' /etc/locale.gen \
    && locale-gen \
    && rm -rf /var/lib/apt/lists/*

ENV LANG=en_US.UTF-8
ENV LC_ALL=en_US.UTF-8

WORKDIR /work
