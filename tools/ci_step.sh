#!/usr/bin/env bash
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 ShRekiSss
# Runs one CI step's command with its output kept in a file, and repeats the last lines as a GitHub annotation when
# it fails: a public repository's run logs need a sign-in, an annotation does not (the .github/workflows ones use it).
#   tools/ci_step.sh LOGFILE -- COMMAND [ARG...]
set -uo pipefail
log=$1
shift
[ "${1:-}" = "--" ] && shift
"$@" 2>&1 | tee "$log"
rc=${PIPESTATUS[0]}
if [ "$rc" -ne 0 ]; then
    msg=$(tail -n 12 "$log" | sed 's/%/%25/g; s/\r//g' | tr '\n' '~' | sed 's/~/ | /g')
    echo "::error::$* exited $rc: $msg"
fi
exit "$rc"
