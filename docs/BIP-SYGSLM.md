# BIP-SYGSLM: Hybrid Post-Quantum Witness Program (SegWit v2)

* **Title:** Hybrid Post-Quantum Witness Program (`OP_2`)
* **Type:** Standards Track (Consensus Soft Fork)
* **Status:** Draft

## Specification

### Witness Program Format
A SY-GSLM output is a native SegWit Version 2 (`OP_2`) output whose `scriptPubKey` is exactly **34 bytes**:
* `0x52` (`OP_2`, witness version `2`)
* `0x20` (push 32 bytes)
* `32-byte witness program`: `SHA256("SY-GSLM/program/v1" || pk_classical || pk_pq)`

### Address Encoding (BIP-350 Bech32m)
Witness Version 2 (`OP_2`) outputs use **Bech32m** (`0x2bc830a3`) with version byte `2` (`bc1z...` on mainnet, `tb1z...` on testnet/signet, `bcrt1z...` on regtest).

### Witness Stack & Verification Rules
1. **Stack Count:** `witness.stack.size() == 1`.
2. **Payload Length:** `witness.stack[0].size() == 2480` bytes (`~620 vBytes`).
3. **Key Binding:** `SHA256("SY-GSLM/program/v1" || pk_classical || pk_pq) == program`.
4. **Hybrid Signature Check:** Both classical and post-quantum lattice signatures verify against the transaction sighash digest.

### Backward Compatibility
Unupgraded nodes evaluate `OP_2` 32-byte witness programs as anyone-can-spend under BIP-141, making SY-GSLM a backward-compatible soft fork.
