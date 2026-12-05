# Testing SY-GSLM on a Local Bitcoin Core Regtest Node

## 1. Build `libsy_gslm_core.a` and CLI Tools
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

## 2. Apply Patch to Bitcoin Core
```bash
git clone https://github.com/bitcoin/bitcoin.git
cd bitcoin
git apply /path/to/sy-gslm-quantum-protocol/patches/bitcoin-core-sygslm.patch
```

## 3. Compile `bitcoind` Linked Against `libsy_gslm_core.a`
```bash
cmake -B build \
  -DCMAKE_CXX_FLAGS="-I/path/to/sy-gslm-quantum-protocol/include" \
  -DCMAKE_EXE_LINKER_FLAGS="/path/to/sy-gslm-quantum-protocol/build/libsy_gslm_core.a"
cmake --build build -j$(nproc)
```

## 4. Run Automated Regtest Node & End-to-End Wallet Flow
```bash
./scripts/run_regtest_demo.sh
python3 scripts/regtest_wallet.py
```
