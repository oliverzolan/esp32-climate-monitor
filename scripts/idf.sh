#!/usr/bin/env bash
# Run ESP-IDF commands from the project root.
set -eo pipefail

project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
local_config="$project_root/scripts/env.local.sh"

if [[ -z "${ESP32_IDF_ACTIVATION:-}" && -f "$local_config" ]]; then
    source "$local_config"
fi

activation_script="${ESP32_IDF_ACTIVATION:-}"
if [[ -z "$activation_script" ]]; then
    if command -v idf.py >/dev/null 2>&1; then
        cd "$project_root"
        export IDF_TARGET=esp32
        exec idf.py "$@"
    fi
    printf '%s\n' "Activate ESP-IDF first, or set ESP32_IDF_ACTIVATION to its activation script." >&2
    exit 1
fi

if [[ ! -f "$activation_script" ]]; then
    printf '%s\n' "ESP-IDF activation script not found: $activation_script" >&2
    exit 1
fi

# The generated activation script expects a shell named bash.
exec /bin/bash -c '
    source "$1" >/dev/null || exit
    cd "$2" || exit
    export IDF_TARGET=esp32
    shift 2
    exec "$IDF_PYTHON_ENV_PATH/bin/python" "$IDF_PATH/tools/idf.py" "$@"
' bash "$activation_script" "$project_root" "$@"
