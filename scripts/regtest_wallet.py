#!/usr/bin/env python3
"""
End-to-End SY-GSLM SegWit v2 (OP_2) Regtest Wallet Helper
"""

import argparse
import json
import subprocess
import sys
from pathlib import Path


def run_cmd(cmd: list[str]) -> str:
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError(f"Command failed: {' '.join(cmd)}\nSTDERR: {res.stderr.strip()}")
    return res.stdout.strip()


def bitcoin_cli(cli_bin: str, datadir: str, wallet: str | None, *args: str) -> str:
    cmd = [cli_bin, "-regtest", f"-datadir={datadir}"]
    if wallet:
        cmd.append(f"-rpcwallet={wallet}")
    cmd.extend(args)
    return run_cmd(cmd)


def main() -> int:
    parser = argparse.ArgumentParser(description="Fund and spend an SY-GSLM OP_2 output on Bitcoin Core Regtest")
    parser.add_argument("--cli", default="./build/bin/bitcoin-cli", help="Path to bitcoin-cli binary")
    parser.add_argument("--datadir", default="/tmp/sygslm-regtest-data", help="Regtest data directory")
    parser.add_argument("--wallet", default="quantum_test_wallet", help="Regtest wallet name")
    parser.add_argument("--encode-bin", default="./build/encode_address", help="Path to encode_address binary")
    parser.add_argument("--tx-bin", default="./build/build_regtest_tx", help="Path to build_regtest_tx binary")
    parser.add_argument("--amount-btc", default="1.0", help="Amount in BTC to lock in OP_2 output")
    args = parser.parse_args()

    for binary in (args.encode_bin, args.tx_bin):
        if not Path(binary).exists():
            print(f"Error: {binary} not found. Build the project first with `cmake --build build`.", file=sys.stderr)
            return 1

    print("=== SY-GSLM END-TO-END REGTEST WALLET FLOW ===")

    addr_out = run_cmd([args.encode_bin])
    op2_spk = ""
    bcrt_addr = ""
    for line in addr_out.splitlines():
        if line.startswith("OP_2 scriptPubKey:"):
            op2_spk = line.split(":", 1)[1].strip()
        elif line.startswith("Regtest Address:"):
            bcrt_addr = line.split(":", 1)[1].strip()

    print(f"[1/6] Derived Regtest Address:  {bcrt_addr}")
    print(f"      Derived OP_2 scriptPubKey: {op2_spk}")

    amount_sats = int(round(float(args.amount_btc) * 100_000_000))
    amount_le_hex = amount_sats.to_bytes(8, "little").hex()
    spk_bytes = bytes.fromhex(op2_spk)
    out_hex = amount_le_hex + f"{len(spk_bytes):02x}" + op2_spk
    unsigned_funding_hex = "02000000" + "00" + "01" + out_hex + "00000000"

    funded = json.loads(
        bitcoin_cli(args.cli, args.datadir, args.wallet, "fundrawtransaction", unsigned_funding_hex)
    )
    signed = json.loads(
        bitcoin_cli(args.cli, args.datadir, args.wallet, "signrawtransactionwithwallet", funded["hex"])
    )
    if not signed.get("complete"):
        raise RuntimeError(f"Failed to sign funding transaction: {signed}")

    funding_txid = bitcoin_cli(args.cli, args.datadir, args.wallet, "sendrawtransaction", signed["hex"])
    print(f"[2/6] Broadcast OP_2 Funding TX: {funding_txid}")

    decoded_funding = json.loads(
        bitcoin_cli(args.cli, args.datadir, args.wallet, "decoderawtransaction", signed["hex"])
    )
    vout = next(
        o["n"] for o in decoded_funding["vout"] if o["scriptPubKey"]["hex"] == op2_spk
    )

    miner_addr = bitcoin_cli(args.cli, args.datadir, args.wallet, "getnewaddress")
    bitcoin_cli(args.cli, args.datadir, args.wallet, "generatetoaddress", "1", miner_addr)
    print(f"[3/6] Confirmed Funding UTXO at {funding_txid}:{vout}")

    dest_addr = bitcoin_cli(args.cli, args.datadir, args.wallet, "getnewaddress", "", "bech32")
    dest_spk = json.loads(
        bitcoin_cli(args.cli, args.datadir, args.wallet, "getaddressinfo", dest_addr)
    )["scriptPubKey"]

    tx_builder_out = run_cmd([args.tx_bin, funding_txid, str(vout), str(amount_sats), dest_spk])
    raw_spend_hex = tx_builder_out.splitlines()[-1].strip()
    print(f"[4/6] Built 2,480-byte SY-GSLM Witness Spend ({len(raw_spend_hex) // 2} raw bytes)")

    spend_txid = bitcoin_cli(args.cli, args.datadir, args.wallet, "sendrawtransaction", raw_spend_hex)
    print(f"[5/6] Broadcast OP_2 Spend TX:   {spend_txid}")

    bitcoin_cli(args.cli, args.datadir, args.wallet, "generatetoaddress", "1", miner_addr)
    tx_info = json.loads(bitcoin_cli(args.cli, args.datadir, args.wallet, "gettransaction", spend_txid))
    print(f"[6/6] Confirmed in Block! Confirmations: {tx_info['confirmations']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
