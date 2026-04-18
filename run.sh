#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_PATH="${ROOT_DIR}/bin/imageRotationNPP"
INPUT_PATH="${ROOT_DIR}/data/Lena.png"
OUTPUT_PATH="${ROOT_DIR}/data/Lena_rotate.pgm"

if [[ ! -x "${BIN_PATH}" ]]; then
	echo "Executable not found at ${BIN_PATH}. Building first..."
	make -C "${ROOT_DIR}"
fi

echo "Running GPU rotation..."
"${BIN_PATH}" --input="${INPUT_PATH}" --output="${OUTPUT_PATH}" --angle=33.5 --interp=linear --iterations=100
echo "Done. Output: ${OUTPUT_PATH}"
