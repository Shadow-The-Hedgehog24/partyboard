#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APP_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

PY=""
FALLBACK_PY=""
for cand in "$APP_DIR/../.venv-linux/bin/python3" "$HOME/mp4env/bin/python3" "$APP_DIR/.venv/bin/python3" "$(command -v python3 || true)"; do
    if [[ -n "$cand" && -x "$cand" ]]; then
        if [[ -z "$FALLBACK_PY" ]]; then
            FALLBACK_PY="$cand"
        fi
        if "$cand" -c "import dolphin_memory_engine" >/dev/null 2>&1; then
            PY="$cand"
            break
        fi
    fi
done

if [[ -z "$PY" && -n "$FALLBACK_PY" ]]; then
    # Auto-bootstrap local venv with dolphin-memory-engine so Dolphin linking works out of the box
    if "$FALLBACK_PY" -m venv "$APP_DIR/.venv" >/dev/null 2>&1 \
        && "$APP_DIR/.venv/bin/pip" install --quiet dolphin-memory-engine >/dev/null 2>&1; then
        PY="$APP_DIR/.venv/bin/python3"
    else
        PY="$FALLBACK_PY"
    fi
fi

if [[ -z "$PY" ]]; then
    echo "ERROR: Python 3 not found." >&2
    exit 1
fi

cd "$APP_DIR"
exec "$PY" "$APP_DIR/bowser_app.py" "$@"
