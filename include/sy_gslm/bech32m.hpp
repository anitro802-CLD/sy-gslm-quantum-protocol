#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace sy_gslm::bech32m {

inline constexpr uint32_t BECH32M_CONST = 0x2bc830a3;
inline constexpr char CHARSET[] = "qpzry9x8gf2tvdw0s3jn54khce6mua7l";

inline int charset_rev(char c) {
    for (int i = 0; i < 32; ++i) {
        if (CHARSET[i] == c) {
            return i;
        }
    }
    return -1;
}

inline uint32_t polymod(const std::vector<uint8_t>& values) {
    uint32_t chk = 1;
    const uint32_t gen[5] = {0x3b6a57b2, 0x26508e6d, 0x1ea119fa, 0x3d4233dd, 0x2a1462b3};
    for (uint8_t v : values) {
        uint8_t top = chk >> 25;
        chk = ((chk & 0x1ffffff) << 5) ^ v;
        for (int i = 0; i < 5; ++i) {
            if ((top >> i) & 1) {
                chk ^= gen[i];
            }
        }
    }
    return chk;
}

inline std::vector<uint8_t> hrp_expand(const std::string& hrp) {
    std::vector<uint8_t> ret;
    ret.reserve(hrp.size() * 2 + 1);
    for (char c : hrp) {
        ret.push_back(static_cast<uint8_t>(c) >> 5);
    }
    ret.push_back(0);
    for (char c : hrp) {
        ret.push_back(static_cast<uint8_t>(c) & 0x1f);
    }
    return ret;
}

inline std::vector<uint8_t> convert_bits(const std::vector<uint8_t>& data, int frombits, int tobits, bool pad) {
    int acc = 0;
    int bits = 0;
    std::vector<uint8_t> ret;
    const int maxv = (1 << tobits) - 1;
    const int max_acc = (1 << (frombits + tobits - 1)) - 1;
    for (uint8_t value : data) {
        if (value >> frombits) {
            throw std::invalid_argument("Input value exceeds bit width");
        }
        acc = ((acc << frombits) | value) & max_acc;
        bits += frombits;
        while (bits >= tobits) {
            bits -= tobits;
            ret.push_back(static_cast<uint8_t>((acc >> bits) & maxv));
        }
    }
    if (pad) {
        if (bits > 0) {
            ret.push_back(static_cast<uint8_t>((acc << (tobits - bits)) & maxv));
        }
    } else if (bits >= frombits || ((acc << (tobits - bits)) & maxv)) {
        throw std::invalid_argument("Invalid bit padding in convert_bits");
    }
    return ret;
}

// Encodes a 32-byte witness program as a SegWit v2 (OP_2) Bech32m address (e.g., bc1z...)
inline std::string encode_segwit_v2(const std::string& hrp, const std::vector<uint8_t>& program) {
    if (program.size() != 32) {
        throw std::invalid_argument("SY-GSLM witness program must be 32 bytes");
    }
    std::vector<uint8_t> data;
    data.push_back(2);  // Witness version 2 (OP_2 -> 'z')
    auto conv = convert_bits(program, 8, 5, true);
    data.insert(data.end(), conv.begin(), conv.end());

    std::vector<uint8_t> values = hrp_expand(hrp);
    values.insert(values.end(), data.begin(), data.end());
    values.insert(values.end(), 6, 0);

    uint32_t mod = polymod(values) ^ BECH32M_CONST;
    for (int i = 0; i < 6; ++i) {
        data.push_back(static_cast<uint8_t>((mod >> (5 * (5 - i))) & 0x1f));
    }

    std::string result = hrp + "1";
    for (uint8_t d : data) {
        result.push_back(CHARSET[d]);
    }
    return result;
}

struct DecodedAddress {
    std::string hrp;
    uint8_t witness_version;
    std::vector<uint8_t> program;
    std::vector<uint8_t> script_pubkey;
};

// Decodes and validates a SegWit v2 (OP_2) Bech32m address (bc1z..., tb1z..., bcrt1z...)
inline DecodedAddress decode_segwit_v2(const std::string& addr) {
    if (addr.size() < 8 || addr.size() > 90) {
        throw std::invalid_argument("Invalid Bech32m address length");
    }

    bool has_lower = false;
    bool has_upper = false;
    std::string lower_addr;
    lower_addr.reserve(addr.size());

    for (unsigned char c : addr) {
        if (c < 33 || c > 126) {
            throw std::invalid_argument("Invalid ASCII character in Bech32m address");
        }
        if (std::islower(c)) has_lower = true;
        if (std::isupper(c)) has_upper = true;
        lower_addr.push_back(static_cast<char>(std::tolower(c)));
    }
    if (has_lower && has_upper) {
        throw std::invalid_argument("Mixed case not allowed in Bech32m address");
    }

    const size_t pos = lower_addr.rfind('1');
    if (pos == std::string::npos || pos == 0 || pos + 7 > lower_addr.size()) {
        throw std::invalid_argument("Invalid HRP separator in Bech32m address");
    }

    std::string hrp = lower_addr.substr(0, pos);
    std::vector<uint8_t> data;
    data.reserve(lower_addr.size() - pos - 1);

    for (size_t i = pos + 1; i < lower_addr.size(); ++i) {
        int val = charset_rev(lower_addr[i]);
        if (val == -1) {
            throw std::invalid_argument("Invalid character in Bech32m data part");
        }
        data.push_back(static_cast<uint8_t>(val));
    }

    std::vector<uint8_t> checksum_input = hrp_expand(hrp);
    checksum_input.insert(checksum_input.end(), data.begin(), data.end());
    if (polymod(checksum_input) != BECH32M_CONST) {
        throw std::invalid_argument("Invalid Bech32m checksum");
    }

    data.resize(data.size() - 6);
    if (data.empty() || data[0] != 2) {
        throw std::invalid_argument("Address is not Witness Version 2 (OP_2)");
    }

    std::vector<uint8_t> prog_5bit(data.begin() + 1, data.end());
    std::vector<uint8_t> program = convert_bits(prog_5bit, 5, 8, false);
    if (program.size() != 32) {
        throw std::invalid_argument("SY-GSLM witness program must decode to 32 bytes");
    }

    std::vector<uint8_t> spk = {0x52, 0x20};
    spk.insert(spk.end(), program.begin(), program.end());

    return DecodedAddress{hrp, 2, std::move(program), std::move(spk)};
}

}  // namespace sy_gslm::bech32m
