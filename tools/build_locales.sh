#!/bin/bash
set -euo pipefail

mkdir -p build/locales
python3 toolchain/locales/genloc.py toolchain/locales/srcs/us.json build/locales/
