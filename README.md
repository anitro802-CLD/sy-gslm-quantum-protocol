# SY-GSLM: Hybrid Post-Quantum Witness Protocol for Bitcoin (SegWit v2)

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://isocpp.org/)
[![Bitcoin](https://img.shields.io/badge/Bitcoin-SegWit%20v2%20(OP__2)-orange.svg)](docs/BIP-SYGSLM.md)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

**SY-GSLM** proposes a backward-compatible Bitcoin soft fork activating **Witness Version 2 (`OP_2`)** (`bc1z...`) for post-quantum UTXO protection using a **2,480-byte hybrid witness payload** (`~620 vBytes`).

## Quickstart
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Tools Included
* `./build/encode_address` — Encode `5220<program>` to `bc1z...`/`tb1z...`/`bcrt1z...` or decode `bc1z...` back to `scriptPubKey`.
* `./build/build_regtest_tx` — Serialize raw BIP-144 SegWit v2 (`OP_2`) spending transactions.
* `scripts/regtest_wallet.py` — End-to-end Python Regtest funding and spending automation.
