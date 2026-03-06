#!/usr/bin/env bash
set -euo pipefail

runner=()
if [[ "${EUID}" -ne 0 ]]; then
  # Prefer non-interactive sudo for CI/tooling usage.
  if [[ "${ALLOW_INTERACTIVE_SUDO:-0}" == "1" ]]; then
    runner=(sudo)
  else
    runner=(sudo -n)
  fi

  if ! "${runner[@]}" true >/dev/null 2>&1; then
    echo "Integration test needs privileged raw Ethernet access." >&2
    echo "Run with sudo, or set ALLOW_INTERACTIVE_SUDO=1 if password prompt is expected." >&2
    exit 1
  fi
fi

if [[ $# -lt 3 ]]; then
  echo "Usage: $0 <switch_bin> <scanner_bin> <interface> [target_ip]" >&2
  exit 1
fi

switch_bin="$1"
scanner_bin="$2"
iface="$3"
target_ip="${4:-}"

if [[ ! -x "$switch_bin" ]]; then
  echo "Switch binary not executable: $switch_bin" >&2
  exit 1
fi

if [[ ! -x "$scanner_bin" ]]; then
  echo "Scanner binary not executable: $scanner_bin" >&2
  exit 1
fi

if strings "$switch_bin" | grep -q "\[pnet-stub\]"; then
  echo "Switch binary is using pnet_stub. Rebuild with embedded/system p-net before integration tests." >&2
  exit 2
fi

tmpdir="$(mktemp -d)"
cleanup() {
  rc=$?
  if [[ -n "${switch_pid:-}" ]]; then
    if [[ ${#runner[@]} -gt 0 ]]; then
      "${runner[@]}" kill "$switch_pid" >/dev/null 2>&1 || true
    else
      kill "$switch_pid" >/dev/null 2>&1 || true
    fi
    wait "$switch_pid" 2>/dev/null || true
  fi

  if [[ "$rc" -ne 0 ]]; then
    echo "Integration test failed. Logs kept at: $tmpdir" >&2
    [[ -f "$tmpdir/local.txt" ]] && { echo "--- local scanner output ---" >&2; cat "$tmpdir/local.txt" >&2; }
    [[ -f "$tmpdir/remote.txt" ]] && { echo "--- remote scanner output ---" >&2; cat "$tmpdir/remote.txt" >&2; }
    [[ -f "$tmpdir/switch.log" ]] && { echo "--- switch output ---" >&2; cat "$tmpdir/switch.log" >&2; }
  else
    rm -rf "$tmpdir"
  fi
}
trap cleanup EXIT

"${runner[@]}" "$switch_bin" "$iface" >"$tmpdir/switch.log" 2>&1 &
switch_pid=$!
sleep 2

set +e
"${runner[@]}" stdbuf -o0 "$scanner_bin" --interface "$iface" --mode local --duration 3 >"$tmpdir/local.txt" 2>&1
local_rc=$?
set -e

# Known upstream scanner issue: local DCP mode can abort during teardown
# after already printing valid discovery results.
if [[ "$local_rc" -ne 0 ]]; then
  echo "Local scanner exited with code $local_rc; validating output anyway." >&2
fi

grep -E "DCP VendorID:\s*0xfeed|DCP VendorID:\s*0xFEED" "$tmpdir/local.txt"
grep -E "DCP DeviceID:\s*0xbe01|DCP DeviceID:\s*0xBE01" "$tmpdir/local.txt"
grep -E "DCP DeviceVendorValue:\s*Managed Switch PN MVP" "$tmpdir/local.txt"

if [[ -n "$target_ip" ]]; then
  "${runner[@]}" stdbuf -o0 "$scanner_bin" --interface "$iface" --mode remote --target "$target_ip" --duration 3 >"$tmpdir/remote.txt" 2>&1

  iface_ip=""
  if command -v ip >/dev/null 2>&1; then
    iface_ip="$(ip -4 -o addr show dev "$iface" 2>/dev/null | awk '{print $4}' | cut -d/ -f1 | head -n1)"
  fi

  if [[ "$target_ip" == "$iface_ip" ]] && grep -q "No devices found\." "$tmpdir/remote.txt"; then
    echo "Remote scan returned no devices for same-host target ($target_ip); skipping strict remote assertions." >&2
  else
    grep -E "Type:\s*Managed Switch PN MVP" "$tmpdir/remote.txt"
    grep -E "Order ID:\s*PN-SWITCH-MVP-4P" "$tmpdir/remote.txt"
    grep -E "SW Version:\s*V\s*1\.0\.0" "$tmpdir/remote.txt"
  fi
fi

echo "Scanner integration test passed. Logs in $tmpdir"