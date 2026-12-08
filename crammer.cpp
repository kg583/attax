#include <algorithm>
#include <cstring>
#include <numeric>
#include "crammer.h"


#define CRAM_DIGITS 12
#define SYMBOLS " !#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_abcdefghijklmnopqrstuvwxyz{|}~"

std::string encode(const int64_t a[NUM_INPUTS], const bool offset_mode) {
    std::string out;
    out.reserve(NUM_INPUTS * CRAM_DIGITS);

    uint8_t continuing = offset_mode;
    for (size_t i = NUM_INPUTS; i > 0;) {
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

std::string cram(const int64_t arr[NUM_INPUTS]) {
    const std::string flat = encode(arr, false);
    const std::string offset = encode(arr, true);

    return "\"" + (offset.length() < flat.length() ? offset : flat) + "\"!";
}
