# Launching a Public SY-GSLM Custom Signet (BIP-325)

1. Build `bitcoind` with `patches/bitcoin-core-sygslm.patch`.
2. Generate a `signetchallenge` on your authority node and share `[signet]` config with peers.
3. Mine blocks using `contrib/signet/miner` and broadcast `OP_2` (`tb1z...`) transactions.
