# Update Dockerfile to exclude venv
FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

# Install build dependencies
RUN apt-get update && apt-get install -y \
    git \
    wget \
    python3 \
    python3-pip \
    cmake \
    ninja-build \
    gcc-arm-none-eabi \
    libnewlib-arm-none-eabi \
    libusb-1.0-0 \
    libusb-dev \
    udev \
    curl \
    && rm -rf /var/lib/apt/lists/*

# Install west
RUN pip3 install --upgrade pip && \
    pip3 install west

# Create workspace
WORKDIR /zmk
ENV PATH="/zmk/app:"

# Copy repository (exclude venv, build, .git)
COPY --chown=root:root . /zmk

# Initialize and update west
RUN cd /zmk/app && \
    west init -l && \
    west update 2>&1 || true

# Default command
CMD ["/bin/bash"]
