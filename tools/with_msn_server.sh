#!/usr/bin/env bash
# Run a command beside a private Escargot server, the open-source successor of the .NET Messenger Service.
#
#   tools/with_msn_server.sh command [arguments]
#
# The server listens on unused ports of this computer only and holds three throwaway accounts. It
# stops and its data is deleted when the command ends. The command finds it through MSN_SERVER
# (host:port), MSN_PASSPORT (the address that checks passwords), MSN_PASSWORD and MSN_NAMES
# (separated by commas).
#
# The first run downloads Escargot and its Python packages into build/. Needs git, curl and Python 3
# with venv. Escargot is licensed for non-commercial use (CC BY-NC 4.0) and is not part of this
# project. Set ESCARGOT to a checkout and ESCARGOT_PYTHON to a Python that can run it to use your own.
set -euo pipefail

commit=9cddb9cfad3e9b09b483527798d7ac37533422a3
root=$(cd "$(dirname "$0")/.." && pwd)
[[ $# -gt 0 ]] || { sed -n '2,14p' "$0" >&2; exit 2; }

source=${ESCARGOT:-$root/build/escargot-$commit}
if [[ ! -f $source/run_all.py ]]; then
    rm -rf "$source"
    git init -q "$source"
    git -C "$source" fetch -q --depth 1 https://gitlab.com/escargot-chat/server.git "$commit"
    git -C "$source" checkout -q FETCH_HEAD
fi
python=${ESCARGOT_PYTHON:-$root/build/escargot-python/bin/python}
if [[ ! -x $python ]]; then
    python3 -m venv "$root/build/escargot-python"
    "$python" -m pip install -q 'sqlalchemy==1.3.24' 'aiohttp>=3.10,<4' jinja2 lxml MarkupSafe pillow pytz \
        python-dateutil cryptography HLL funcli
fi

work=$(mktemp -d)
pid=
finish() {
    status=$?
    if [[ -n $pid ]]; then
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    fi
    if ((status)) && [[ -f $work/server.log ]]; then
        echo "--- last lines of the server log" >&2
        tail -n 25 "$work/server.log" >&2
    fi
    [[ -n ${MSN_KEEP_LOG:-} ]] && cp "$work/server.log" "$MSN_KEEP_LOG"
    rm -rf "$work"
    exit "$status"
}
trap finish EXIT

# Unused ports, so that a server you already run is left alone.
read -r server rooms passport < <(python3 - <<'PY'
import socket
held = [socket.socket() for _ in range(3)]
for s in held:
    s.bind(("127.0.0.1", 0))
print(*(s.getsockname()[1] for s in held))
PY
)
export MSN_SERVER=127.0.0.1:$server MSN_ROOMS=127.0.0.1:$rooms MSN_PASSWORD=openmsn-check
export MSN_PASSPORT_HOST=127.0.0.1:$passport MSN_PASSPORT=http://127.0.0.1:$passport/rdr/pprdr.asp
export MSN_NAMES=${MSN_NAMES:-ann@example.com,ben@example.com,cat@example.com}
"$python" -W ignore "$root/tools/run_escargot.py" "$source" "$work" > "$work/server.log" 2>&1 &
pid=$!
for _ in $(seq 200); do
    curl -sf -o /dev/null "$MSN_PASSPORT" && break
    kill -0 "$pid" 2>/dev/null || { echo "The server did not start." >&2; exit 1; }
    sleep 0.1
done
"$@"
