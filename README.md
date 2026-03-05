# p-net-eth-switch

MVP for a managed switch PROFINET presence endpoint using `p-net`.

Current goal:
- Be discoverable in TIA Portal / CODESYS scans
- Support DCP assignment of station name and IP
- Use generic lab identity values and matching GSDML

## Repository status
- `external/p-net` added as submodule dependency
- Minimal endpoint app under `src/`
- Initial GSDML draft under `gsdml/`

## Build

This repository currently expects `pnet_api.h` from `external/p-net/include` and a linkable `libpnet` available in your system linker paths.

```bash
cmake -S . -B build
cmake --build build
```

## Run

Raw Ethernet access typically requires elevated privileges:

```bash
sudo ./build/pn_switch_discovery eth0
```

Replace `eth0` with your PROFINET-facing interface.

## MVP acceptance

See `docs/mvp-validation.md`.

## Important

`p-net` is dual-licensed (GPLv3/commercial). Verify your licensing path before product usage.
