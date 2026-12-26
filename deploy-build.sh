#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
# Build machines and running instances may use different CPU models.
make -B all CXXFLAGS="-std=c++17 -Wall -Wextra -O3"
npm --prefix backend ci --omit=dev
npm --prefix frontend ci --include=dev
npm --prefix frontend run build
