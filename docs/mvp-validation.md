# MVP validation checklist (Option B)

## Scope
- Discover endpoint in PROFINET scan
- Assign station name and IP via DCP
- Keep assigned values after restart (persistent storage)
- Expose a 4-port gigabit logical switch model for engineering tools
- Verify local DCP and remote RPC scanner output

## Preconditions
- App running with raw Ethernet access on target interface
- `runtime/` directory writable
- TIA Portal or CODESYS on same L2 network
- `profinet_scanner` built and available for integration test
- `pn_switch_discovery` linked against real `libpnet` (not `pnet_stub`)

## Test cases
1. **Scan**
   - Run local scan:
     - `sudo ./build/SendPacket/pn_scanner --interface <iface> --mode local --duration 3`
   - Expected: output contains `DCP VendorID: 0xFEED`, `DCP DeviceID: 0xBE01`, and product string

2. **Remote RPC details**
   - Run remote scan:
     - `sudo ./build/SendPacket/pn_scanner --interface <iface> --mode remote --target <ip> --duration 3`
   - Expected: output contains type/annotation values including order ID `PN-SWITCH-MVP-4P` and version `V 1.0.0`
   - Note: Remote scan against the same host/NIC used by the scanner can return no devices because packets are self-generated at L2. Validate remote mode from a second host for strict end-to-end checks.

3. **Set station name**
   - Assign a valid PROFINET station name
   - Expected: operation succeeds and reflected on rescan

4. **Set IP parameters**
   - Assign IP, subnet mask, gateway
   - Expected: operation succeeds and device responds with new values

5. **Persistence**
   - Restart application/device
   - Expected: station name and IP remain

6. **Factory reset (future)**
   - Trigger reset mode 99 and verify defaults restored

7. **Automated integration script**
   - Run with scanner binary path and interface:
     - `sudo tests/run_scanner_integration.sh ./build/pn_switch_discovery <scanner-bin> <iface> [target-ip]`
   - If you run the script without `sudo`, it will attempt non-interactive sudo and fail fast with guidance.
   - To allow password prompt flow, set `ALLOW_INTERACTIVE_SUDO=1`.
   - Script runs scanner with unbuffered output and accepts the known upstream local-mode `munmap_chunk()` teardown crash if required DCP fields were already printed.
   - Expected: script exits 0 and confirms local checks (and remote checks when target is not a same-host limitation case)

## Notes
- Generic IDs are for lab MVP only.
- Production release must use PI-assigned vendor identity.
- On startup, default IP/mask/gateway are seeded from the selected Linux interface so remote RPC has a non-zero address before DCP Set operations.
