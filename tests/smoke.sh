#!/bin/sh
set -eu

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM

version="$(./sfetch --version)"
case "$version" in
    "SmartFetch 1.1.0"*) ;;
    *) echo "Unexpected version output: $version" >&2; exit 1 ;;
esac

./sfetch >/dev/null
./sfetch --help | grep -q -- '--json'
./sfetch --json > "$tmpdir/data.json"
jq -e '
    type == "object" and
    .version == "1.1.0" and
    has("os") and has("kernel") and has("cpu") and
    has("battery") and has("network_interface")
' "$tmpdir/data.json" >/dev/null

./sfetch --no-color --no-ascii >/dev/null
./sfetch --logo arch --no-color >/dev/null
./sfetch --config config.example --no-ascii >/dev/null

cat > "$tmpdir/config" <<'EOF'
# A single field is valid, and inline comments are supported.
show = os # only display the operating system
logo = auto
colors = false
ascii = false
EOF
./sfetch --config "$tmpdir/config" > "$tmpdir/config-output"
grep -q 'OS' "$tmpdir/config-output"
if grep -q "$(printf '\033')" "$tmpdir/config-output"; then
    echo "ANSI escape sequence found with colors disabled" >&2
    exit 1
fi

cat > "$tmpdir/bad-config" <<'EOF'
unknown_option = true
EOF
./sfetch --config "$tmpdir/bad-config" --no-ascii >/dev/null 2>"$tmpdir/config-error"
grep -q 'invalid config' "$tmpdir/config-error"

if ./sfetch --not-a-real-option >"$tmpdir/unknown" 2>&1; then
    echo "Unknown options unexpectedly succeeded" >&2
    exit 1
fi

if ./sfetch --logo not-a-logo >"$tmpdir/bad-logo" 2>&1; then
    echo "Invalid logo unexpectedly succeeded" >&2
    exit 1
fi

echo "SmartFetch smoke tests passed."
