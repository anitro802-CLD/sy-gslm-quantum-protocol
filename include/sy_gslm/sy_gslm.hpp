#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace sy_gslm {

using Hash256 = std::array<uint8_t, 32>;

inline constexpr uint8_t WITNESS_VERSION = 0x52;   // OP_2
inline constexpr uint8_t PUSH_32_BYTES = 0x20;     // 32-byte pushdata
inline constexpr size_t SCRIPT_PUBKEY_SIZE = 34;   // 0x52 0x20 <32-byte-program>
inline constexpr size_t WITNESS_PAYLOAD_SIZE = 2480;

struct HybridKeyPair {
    Hash256 seed{};
    std::array<uint8_t, 32> classical_pub{};
    std::array<uint8_t, 1312> pq_pub{};

    std::vector<uint8_t> derive_script_pubkey() const;
    Hash256 derive_witness_program() const;
};

class CosmicHybridSigner {
public:
    static HybridKeyPair generate_keypair(const Hash256& seed);
    static std::vector<uint8_t> sign_spend(const HybridKeyPair& kp, const Hash256& sighash);
};

class CosmicHybridVerifier {
public:
    static bool verify_spend(std::span<const uint8_t> script_pubkey,
                             std::span<const uint8_t> witness_blob,
                             const Hash256& sighash);
};

}  // namespace sy_gslm
