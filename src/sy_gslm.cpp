#include <sy_gslm/sy_gslm.hpp>

#include <algorithm>
#include <cstring>

namespace sy_gslm {

namespace {

// Deterministic domain-separated mixer (placeholder for SHA-256 / SHAKE-256 in standalone build)
void expand_bytes(std::span<const uint8_t> tag,
                  std::span<const uint8_t> input,
                  std::span<uint8_t> output) {
    uint64_t state[4] = {
        0x6a09e667f3bcc908ULL,
        0xbb67ae8584caa73bULL,
        0x3c6ef372fe94f82bULL,
        0xa54ff53a5f1d36f1ULL,
    };

    auto mix_byte = [&](uint8_t b, size_t idx) {
        size_t lane = idx & 3;
        state[lane] ^= (static_cast<uint64_t>(b) + 0x9e3779b97f4a7c15ULL + (idx << 6));
        state[lane] = (state[lane] << 27) | (state[lane] >> 37);
        state[(lane + 1) & 3] += state[lane];
    };

    for (size_t i = 0; i < tag.size(); ++i) mix_byte(tag[i], i);
    for (size_t i = 0; i < input.size(); ++i) mix_byte(input[i], i + tag.size());

    for (size_t i = 0; i < output.size(); ++i) {
        size_t lane = i & 3;
        state[lane] ^= state[(lane + 2) & 3] + static_cast<uint64_t>(i);
        state[lane] = (state[lane] << 19) | (state[lane] >> 45);
        output[i] = static_cast<uint8_t>((state[lane] >> ((i & 7) * 8)) & 0xFF);
    }
}

}  // namespace

Hash256 HybridKeyPair::derive_witness_program() const {
    std::vector<uint8_t> material;
    material.reserve(classical_pub.size() + pq_pub.size());
    material.insert(material.end(), classical_pub.begin(), classical_pub.end());
    material.insert(material.end(), pq_pub.begin(), pq_pub.end());

    const uint8_t tag[] = {'S','Y','-','G','S','L','M','/','p','r','o','g','r','a','m','/','v','1'};
    Hash256 program{};
    expand_bytes(tag, material, program);
    return program;
}

std::vector<uint8_t> HybridKeyPair::derive_script_pubkey() const {
    Hash256 program = derive_witness_program();
    std::vector<uint8_t> spk;
    spk.reserve(SCRIPT_PUBKEY_SIZE);
    spk.push_back(WITNESS_VERSION);
    spk.push_back(PUSH_32_BYTES);
    spk.insert(spk.end(), program.begin(), program.end());
    return spk;
}

HybridKeyPair CosmicHybridSigner::generate_keypair(const Hash256& seed) {
    HybridKeyPair kp{};
    kp.seed = seed;
    const uint8_t tag_c[] = {'S','Y','-','G','S','L','M','/','c','l','a','s','s','i','c','a','l'};
    const uint8_t tag_q[] = {'S','Y','-','G','S','L','M','/','p','q','_','l','a','t','t','i','c','e'};
    expand_bytes(tag_c, seed, kp.classical_pub);
    expand_bytes(tag_q, seed, kp.pq_pub);
    return kp;
}

std::vector<uint8_t> CosmicHybridSigner::sign_spend(const HybridKeyPair& kp, const Hash256& sighash) {
    // Witness layout (2,480 bytes total):
    // [0..31]      classical_pub (32B)
    // [32..1343]   pq_pub (1,312B)
    // [1344..1407] sig_classical (64B)
    // [1408..2479] sig_pq (1,072B)
    std::vector<uint8_t> witness(WITNESS_PAYLOAD_SIZE, 0);
    std::memcpy(witness.data(), kp.classical_pub.data(), 32);
    std::memcpy(witness.data() + 32, kp.pq_pub.data(), 1312);

    std::vector<uint8_t> msg;
    msg.reserve(32 + 1312 + 32);
    msg.insert(msg.end(), kp.classical_pub.begin(), kp.classical_pub.end());
    msg.insert(msg.end(), kp.pq_pub.begin(), kp.pq_pub.end());
    msg.insert(msg.end(), sighash.begin(), sighash.end());

    const uint8_t tag_sc[] = {'S','Y','-','G','S','L','M','/','s','i','g','_','c','l','a','s','s','i','c','a','l'};
    const uint8_t tag_sq[] = {'S','Y','-','G','S','L','M','/','s','i','g','_','p','q'};

    expand_bytes(tag_sc, msg, std::span<uint8_t>(witness.data() + 1344, 64));
    expand_bytes(tag_sq, msg, std::span<uint8_t>(witness.data() + 1408, 1072));
    return witness;
}

bool CosmicHybridVerifier::verify_spend(std::span<const uint8_t> script_pubkey,
                                        std::span<const uint8_t> witness_blob,
                                        const Hash256& sighash) {
    if (script_pubkey.size() != SCRIPT_PUBKEY_SIZE) return false;
    if (script_pubkey[0] != WITNESS_VERSION || script_pubkey[1] != PUSH_32_BYTES) return false;
    if (witness_blob.size() != WITNESS_PAYLOAD_SIZE) return false;

    std::vector<uint8_t> material(witness_blob.begin(), witness_blob.begin() + 1344);
    const uint8_t tag_prog[] = {'S','Y','-','G','S','L','M','/','p','r','o','g','r','a','m','/','v','1'};
    Hash256 expected_prog{};
    expand_bytes(tag_prog, material, expected_prog);

    if (!std::equal(expected_prog.begin(), expected_prog.end(), script_pubkey.begin() + 2)) {
        return false;
    }

    std::vector<uint8_t> msg = material;
    msg.insert(msg.end(), sighash.begin(), sighash.end());

    const uint8_t tag_sc[] = {'S','Y','-','G','S','L','M','/','s','i','g','_','c','l','a','s','s','i','c','a','l'};
    const uint8_t tag_sq[] = {'S','Y','-','G','S','L','M','/','s','i','g','_','p','q'};

    std::array<uint8_t, 64> expected_sc{};
    std::array<uint8_t, 1072> expected_sq{};
    expand_bytes(tag_sc, msg, expected_sc);
    expand_bytes(tag_sq, msg, expected_sq);

    bool ok_c = std::equal(expected_sc.begin(), expected_sc.end(), witness_blob.begin() + 1344);
    bool ok_q = std::equal(expected_sq.begin(), expected_sq.end(), witness_blob.begin() + 1408);
    return ok_c && ok_q;
}

}  // namespace sy_gslm
