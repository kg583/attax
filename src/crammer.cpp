#include <algorithm>
#include <numeric>
#include <regex>
#include "crammer.h"

#define CRAM_DIGITS 12
#define SYMBOLS " !#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_abcdefghijklmnopqrstuvwxyz{|}~"

std::string encode(const int64_t a[NUM_TARGETS], const bool offset_mode) {
    std::string out;
    out.reserve(NUM_TARGETS * CRAM_DIGITS);

    uint8_t continuing = offset_mode;
    for (size_t i = NUM_TARGETS; i > 0;) {
        i--;
        const int64_t number = offset_mode && i ? a[i] - a[i - 1] : a[i];
        int64_t remain = std::abs(number);

        for (; remain > 22; remain /= 46, continuing = 1) {
            out.push_back(SYMBOLS[remain % 46 * 2 + continuing]);
        }
        out.push_back(SYMBOLS[remain * 4 + (number < 0) * 2 + continuing]);
        continuing = 0;
    }

    std::ranges::reverse(out);
    return out;
}

std::string cram(const int64_t arr[NUM_TARGETS]) {
    const std::string flat = encode(arr, false);
    const std::string offset = encode(arr, true);

    return "\"" + (offset.length() < flat.length() ? offset : flat) + "\"!";
}

std::string compress_int_array(const int64_t arr[NUM_TARGETS]) {
    std::string best;
    for (const auto strat : {cram, ascii_shorten}) {
        if (const std::string out = strat(arr); best.empty() || (!out.empty() && out.length() < best.length())) {
            best = out;
        }
    }

    return best;
}

std::string ascii_shorten(const int64_t arr[NUM_TARGETS]) {
    if (std::any_of(arr, arr + NUM_TARGETS, [](const int64_t val){return val < 32 || val > 127;})) {
        return "";
    }

    switch (const std::string content = std::string(arr, arr + NUM_TARGETS); content.length()) {
        case 0: return "";
        case 1: return "'" + content;
        case 2: return "." + content;
        default: return "\"" + std::regex_replace(content, std::regex("\""), "\\\"") + "\"";
    }
}
