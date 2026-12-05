#!/usr/bin/env bash
set -euo pipefail

BITCOIND_BIN="${BITCOIND_BIN:-./build/bin/bitcoind}"
BITCOIN_CLI_BIN="${BITCOIN_CLI_BIN:-./build/bin/bitcoin-cli}"
DATADIR="/tmp/sygslm-regtest-data"

echo "=== SY-GSLM BITCOIN CORE REGTEST LAUNCHER ==="

rm -rf "$DATADIR"
mkdir -p "$DATADIR"

echo "[1/4] Starting local bitcoind in -regtest mode..."
"$BITCOIND_BIN" -regtest -datadir="$DATADIR" -daemon -fallbackfee=0.0001
sleep 2

trap '"$BITCOIN_CLI_BIN" -regtest -datadir="$DATADIR" stop >/dev/null 2>&1 || true' EXIT

echo "[2/4] Creating local Regtest wallet and mining 101 blocks..."
"$BITCOIN_CLI_BIN" -regtest -datadir="$DATADIR" createwallet "quantum_test_wallet" >/dev/null
MINER_ADDR=$("$BITCOIN_CLI_BIN" -regtest -datadir="$DATADIR" getnewaddress)
"$BITCOIN_CLI_BIN" -regtest -datadir="$DATADIR" generatetoaddress 101 "$MINER_ADDR" >/dev/null

BALANCE=$("$BITCOIN_CLI_BIN" -regtest -datadir="$DATADIR" getbalance)
BLOCKS=$("$BITCOIN_CLI_BIN" -regtest -datadir="$DATADIR" getblockcount)

echo "[3/4] Regtest Node Active | Block Height: $BLOCKS | Spendable Balance: $BALANCE BTC"
echo "[4/4] Ready to broadcast SegWit v2 (OP_2) SY-GSLM post-quantum transactions!"
