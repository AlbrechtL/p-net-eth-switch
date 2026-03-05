# MVP validation checklist (Option B)

## Scope
- Discover endpoint in PROFINET scan
- Assign station name and IP via DCP
- Keep assigned values after restart (persistent storage)

## Preconditions
- App running with raw Ethernet access on target interface
- `runtime/` directory writable
- TIA Portal or CODESYS on same L2 network

## Test cases
1. **Scan**
   - Open PROFINET online scan (accessible devices)
   - Expected: device appears with generic identity

2. **Set station name**
   - Assign a valid PROFINET station name
   - Expected: operation succeeds and reflected on rescan

3. **Set IP parameters**
   - Assign IP, subnet mask, gateway
   - Expected: operation succeeds and device responds with new values

4. **Persistence**
   - Restart application/device
   - Expected: station name and IP remain

5. **Factory reset (future)**
   - Trigger reset mode 99 and verify defaults restored

## Notes
- Generic IDs are for lab MVP only.
- Production release must use PI-assigned vendor identity.
