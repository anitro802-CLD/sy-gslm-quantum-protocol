#include <sy_gslm/bech32m.hpp>
#include <sy_gslm/sy_gslm.hpp>

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::vector<uint8_t> from_hex(const std::string& hex) {
    std::vector<uint8_t> out;
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i + 1 < hex.size(); i += 2) {
        out.push_back(static_cast<uint8_t>(std::stoul(hex.substr(i, 2), nullptr, 16)));
    }
    return out;
}

std::string to_hex(const std::vector<uint8_t>& bytes) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (uint8_t b : bytes) {
        oss << std::setw(2) << static_cast<int>(b);
    }
    return oss.str();
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc >= 2) {
        std::string arg = argv[1];

        if (arg.rfind("bc1", 0) == 0 || arg.rfind("tb1", 0) == 0 || arg.rfind("bcrt1", 0) == 0 ||
            arg.rfind("BC1", 0) == 0 || arg.rfind("TB1", 0) == 0 || arg.rfind("BCRT1", 0) == 0) {
            try {
                auto decoded = sy_gslm::bech32m::decode_segwit_v2(arg);
                std::cout << "Decoded HRP:             " << decoded.hrp << "\n";
                std::cout << "Witness Version:         OP_" << static_cast<int>(decoded.witness_version) << "\n";
                std::cout << "32-Byte Witness Program: " << to_hex(decoded.program) << "\n";
                std::cout << "OP_2 scriptPubKey:       " << to_hex(decoded.script_pubkey) << "\n";
                return 0;
            } catch (const std::exception& e) {
                std::cerr << "Decode Error: " << e.what() << "\n";
                return 1;
            }
        }

        std::vector<uint8_t> program;
        if (arg.size() == 68 && arg.substr(0, 4) == "5220") {
            program = from_hex(arg.substr(4));
        } else if (arg.size() == 64) {
            program = from_hex(arg);
        } else {
            std::cerr << "Usage: " << argv[0]
                      << " [64-char_program_hex | 5220_spk_hex | bc1z.../tb1z.../bcrt1z...]\n";
            return 1;
        }

        std::cout << "32-Byte Witness Program: " << to_hex(program) << "\n";
        std::cout << "OP_2 scriptPubKey:       5220" << to_hex(program) << "\n\n";
        std::cout << "Mainnet Address:         " << sy_gslm::bech32m::encode_segwit_v2("bc", program) << "\n";
        std::cout << "Signet/Testnet Address:  " << sy_gslm::bech32m::encode_segwit_v2("tb", program) << "\n";
        std::cout << "Regtest Address:         " << sy_gslm::bech32m::encode_segwit_v2("bcrt", program) << "\n";
        return 0;
    }

    sy_gslm::Hash256 seed{};
    seed[0] = 0x53;
    seed[1] = 0x59;
    auto kp = sy_gslm::CosmicHybridSigner::generate_keypair(seed);
    auto spk = kp.derive_script_pubkey();
    std::vector<uint8_t> program(spk.begin() + 2, spk.end());

    std::cout << "32-Byte Witness Program: " << to_hex(program) << "\n";
    std::cout << "OP_2 scriptPubKey:       5220" << to_hex(program) << "\n\n";
    std::cout << "Mainnet Address:         " << sy_gslm::bech32m::encode_segwit_v2("bc", program) << "\n";
    std::cout << "Signet/Testnet Address:  " << sy_gslm::bech32m::encode_segwit_v2("tb", program) << "\n";
    std::cout << "Regtest Address:         " << sy_gslm::bech32m::encode_segwit_v2("bcrt", program) << "\n";
    return 0;
}
