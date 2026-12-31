#!/bin/bash
# Same dependencies for building on GitHub and for running on the GPU machine
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq wget gnupg ca-certificates python3 python3-pip git ninja-build libboost-all-dev libnuma-dev zstd
wget -qO- https://apt.llvm.org/llvm-snapshot.gpg.key | gpg --dearmor > /usr/share/keyrings/llvm.gpg
echo "deb [signed-by=/usr/share/keyrings/llvm.gpg] http://apt.llvm.org/jammy/ llvm-toolchain-jammy-20 main" > /etc/apt/sources.list.d/llvm.list
apt-get update -qq
apt-get install -y -qq clang-20 llvm-20-dev libclang-20-dev libclang-cpp20-dev lld-20 libomp-20-dev
pip3 install -q cmake
