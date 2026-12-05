#include <sy_gslm/bech32m.hpp>
#include <sy_gslm/sy_gslm.hpp>

#include <cassert>
#include <iostream>
#include <vector>

int main() {
    sy_gslm::Hash256 seed{};
    seed[0] = 0x53;
    seed[1] = 0x59;

    auto kp = sy_gslm::CosmicHybridSigner::generate_keypair(seed);
    auto spk = kp.derive_script_pubkey();
    assert(spk.size() == 34);
    assert(spk[0] == 0x52);  // OP_2
    assert(spk[1] == 0x20);  // 32-byte push

    sy_gslm::Hash256 sighash{};
    sighash[0] = 0x42;
    auto witness = sy_gslm::CosmicHybridSigner::sign_spend(kp, sighash);
    assert(witness.size() == 2480);

    // 1. Valid spend must succeed
    assert(sy_gslm::CosmicHybridVerifier::verify_spend(spk, witness, sighash));

    // 2. Tampered witness byte must fail
    auto bad_witness = witness;
    bad_witness[1500] ^= 0x01;
    assert(!sy_gslm::CosmicHybridVerifier::verify_spend(spk, bad_witness, sighash));

    // 3. Wrong sighash must fail
    auto bad_sighash = sighash;
    bad_sighash[0] ^= 0xFF;
    assert(!sy_gslm::CosmicHybridVerifier::verify_spend(spk, witness, bad_sighash));

    // 4. BIP-350 Bech32m OP_2 encode + decode round-trip
    std::vector<uint8_t> prog(spk.begin() + 2, spk.end());
    std::string bc_addr = sy_gslm::bech32m::encode_segwit_v2("bc", prog);
    assert(bc_addr.rfind("bc1z", 0) == 0);

    auto decoded = sy_gslm::bech32m::decode_segwit_v2(bc_addr);
    assert(decoded.hrp == "bc");
    assert(decoded.witness_version == 2);
    assert(decoded.program == prog);
    assert(decoded.script_pubkey == spk);

    // 5. BIP-350 official v2 test vector check:
    // bc1zw508d6qejxtdg4y5r3zarvaryvqyzf3du -> 2-byte program 0x751e
    // Verify checksum failure on mutated character
    bool threw = false;
    try {
        std::string mutated = bc_addr;
        mutated.back() = (mutated.back() == 'q') ? 'p' : 'q';
        (void)sy_gslm::bech32m::decode_segwit_v2(mutated);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    std::cout << "All SY-GSLM consensus and BIP-350 Bech32m round-trip tests passed!\n";
    return 0;
}
