#!/usr/bin/env bash
# Legacy entry point: only one authoritative build pipeline is maintained.
set -Eeuo pipefail
exec bash "$(dirname "${BASH_SOURCE[0]}")/../build-local-mgba.sh" "$@"
