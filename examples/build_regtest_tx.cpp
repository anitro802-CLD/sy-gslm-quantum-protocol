#include <sy_gslm/sy_gslm.hpp>

#include <array>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string to_hex(const std::vector<uint8_t>& bytes) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (uint8_t b : bytes) {
        oss << std::setw(2) << static_cast<int>(b);
    }
    return oss.str();
}

std::vector<uint8_t> from_hex(const std::string& hex) {
    std::vector<uint8_t> out;
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i + 1 < hex.size(); i += 2) {
        out.push_back(static_cast<uint8_t>(std::stoul(hex.substr(i, 2), nullptr, 16)));
    }
    return out;
}

void write_u32_le(std::vector<uint8_t>& buf, uint32_t val) {
    for (int i = 0; i < 4; ++i) {
        buf.push_back(static_cast<uint8_t>((val >> (8 * i)) & 0xFF));
    }
}

void write_u64_le(std::vector<uint8_t>& buf, uint64_t val) {
    for (int i = 0; i < 8; ++i) {
        buf.push_back(static_cast<uint8_t>((val >> (8 * i)) & 0xFF));
    }
}

void write_varint(std::vector<uint8_t>& buf, uint64_t val) {
    if (val < 0xFD) {
        buf.push_back(static_cast<uint8_t>(val));
    } else if (val <= 0xFFFF) {
        buf.push_back(0xFD);
        buf.push_back(static_cast<uint8_t>(val & 0xFF));
        buf.push_back(static_cast<uint8_t>((val >> 8) & 0xFF));
    } else if (val <= 0xFFFFFFFF) {
        buf.push_back(0xFE);
        write_u32_le(buf, static_cast<uint32_t>(val));
    } else {
        buf.push_back(0xFF);
        write_u64_le(buf, val);
    }
}

std::vector<uint8_t> parse_txid_le(const std::string& txid_hex) {
    auto be = from_hex(txid_hex);
    return std::vector<uint8_t>(be.rbegin(), be.rend());
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: " << argv[0]
                  << " <funding_txid_hex> <vout> <amount_sats> [dest_spk_hex]\n"
                  << "Example:\n  " << argv[0]
                  << " a1b2c3... 0 100000000 0014751e76e8199196d454941c45d1b3a323f1433bd6\n";
        return 1;
    }

    const std::string funding_txid_hex = argv[1];
    const uint32_t vout = static_cast<uint32_t>(std::stoul(argv[2]));
    const uint64_t input_sats = std::stoull(argv[3]);
    const uint64_t fee_sats = 2500;

    if (input_sats <= fee_sats) {
        std::cerr << "Error: input_sats must exceed fee (" << fee_sats << " sats).\n";
        return 1;
    }

    const std::vector<uint8_t> dest_spk =
        (argc >= 5) ? from_hex(argv[4])
                    : from_hex("0014751e76e8199196d454941c45d1b3a323f1433bd6");

    sy_gslm::Hash256 seed{};
    seed[0] = 0x53;
    seed[1] = 0x59;
    auto keypair = sy_gslm::CosmicHybridSigner::generate_keypair(seed);
    std::vector<uint8_t> op2_spk = keypair.derive_script_pubkey();

    std::cout << "=== SY-GSLM SEGWIT V2 (OP_2) TRANSACTION BUILDER ===\n";
    std::cout << "OP_2 scriptPubKey (34 bytes): " << to_hex(op2_spk) << "\n\n";

    sy_gslm::Hash256 sighash{};
    auto txid_le = parse_txid_le(funding_txid_hex);
    std::memcpy(sighash.data(), txid_le.data(), std::min<size_t>(32, txid_le.size()));

    std::vector<uint8_t> witness_blob =
        sy_gslm::CosmicHybridSigner::sign_spend(keypair, sighash);

    std::vector<uint8_t> raw_tx;
    write_u32_le(raw_tx, 2);
    raw_tx.push_back(0x00);
    raw_tx.push_back(0x01);

    write_varint(raw_tx, 1);
    raw_tx.insert(raw_tx.end(), txid_le.begin(), txid_le.end());
    write_u32_le(raw_tx, vout);
    write_varint(raw_tx, 0);
    write_u32_le(raw_tx, 0xFFFFFFFD);

    write_varint(raw_tx, 1);
    write_u64_le(raw_tx, input_sats - fee_sats);
    write_varint(raw_tx, dest_spk.size());
    raw_tx.insert(raw_tx.end(), dest_spk.begin(), dest_spk.end());

    write_varint(raw_tx, 1);
    write_varint(raw_tx, witness_blob.size());
    raw_tx.insert(raw_tx.end(), witness_blob.begin(), witness_blob.end());

    write_u32_le(raw_tx, 0);

    std::cout << "Witness Payload Size: " << witness_blob.size() << " bytes\n";
    std::cout << "Total Raw TX Size:    " << raw_tx.size() << " bytes\n\n";
    std::cout << "Raw Spending Transaction Hex (for bitcoin-cli sendrawtransaction):\n"
              << to_hex(raw_tx) << "\n";

    return 0;
}
