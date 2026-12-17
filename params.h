#ifndef PARAMS_H
#define PARAMS_H

#include <stdint.h>
#include <algorithm>
#include <array>
#include <string>
#include "match.h"
#include "ops.h"


/* Standard settings */

#define MAX_LENGTH 8

// Cache prefixes up to this length before switching to DFS
#define MAX_CACHE_LENGTH 6

// Include literals where 0 <= n <= MAX_LITERAL
// Digits 0..9 and A (10) are always enabled
#define MAX_LITERAL 99

// Whether _ is set to each input value
#define USE_CURRENT true

static constexpr int64_t INPUTS[] = {
    1, 2, 3, 4
};

static constexpr int64_t TARGETS[] = {
    4495, 2332880, 177910271, 5076503124
};

// Initial register values for each input; leave empty for no initialization
// Example: static constexpr std::array<int64_t, 4> INITIAL_X[] = {1, 2, 3, 4};
static constexpr std::array<int64_t, 0> INITIAL_X = {};
static constexpr std::array<int64_t, 0> INITIAL_Y = {};


/* Matcher settings */

// Matcher type for comparing expression output to TARGETS
// Can be Default(), Truthy(), Mod(n), or Custom() w/ matcher defined below
static constexpr auto MATCHER = Default();

constexpr int64_t Custom::transform(int64_t val) const {
    return val;
}

constexpr bool Custom::match(int64_t actual, int64_t target) const {
    return transform(actual) == transform(target);
}


/* Speed settings (may discard useful expressions) */

// Prime factorization will not be attempted on values above MAX_FACTOR
// Factorization *can* be done over the entire signed 64-bit range, but may be abysmally slow
#define MAX_FACTOR INT32_MAX

// Discard any expressions yielding an intermediate value not satisfying MIN_VALUE <= x <= MAX_VALUE
// These constraints are *not* applied to the final value of an expression during DFS
#define MIN_VALUE INT64_MIN
#define MAX_VALUE INT64_MAX

// If the MATCHER is Truthy, use only boolean ops at the end of an expression during DFS
#define FINAL_BOOLEAN false


static std::vector OPS = {
    // Stack
    Op("a", alter_stack, 0),
    Op("b", both_copy, 2),
    Op("c", copy, 1),
    // Op("d", discard, -1),
    Op("n", next, 1),
    Op("[", under, 1),
    Op::tuck("O", 1),
    Op("s", swap, 0),
    Op::tuck("Z", 0),

    // Numerics
    Op::binary("+", add),
    Op::binary("-", sub),
    Op::binary("*", mul),
    Op::binary("/", div_floor),
    Op::binary("%", mod),
    Op::binary("#", pow_floor),
    Op::unary("^", inc),
    Op::unary("v", dec),
    Op::unary("h", halve),
    Op::unary("H", unhalve),
    Op::binary("I", bit_and),
    Op::binary("M", bit_or),
    Op::binary("S", bit_xor),
    Op::unary("J", square, Image::Nonnegative),
    Op::unary("N", negate),
    Op::binary("t", min),
    Op::binary("T", max),
    Op::push("U", -1),

    Op("|%", divmod),
    Op::binary("|/", div_all),
    Op::binary("|<", shift_left),
    Op::binary("|>", shift_right),
    Op::unary("|1", parity_sign, Image::Sign),
    Op::unary("|2", two_power, Image::Positive),
    Op::unary("|5", nth_fib, Image::Nonnegative),
    Op::unary("|6", nth_prime),
    Op::unary("|a", abs_value, Image::Nonnegative),
    Op::unary("|A", ten_power, Image::Positive),
    Op::binary("|C", choose, Image::Nonnegative),
    Op::unary("|e", is_even, Image::Boolean),
    Op::unary("|F", factorial, Image::Positive),
    Op::binary("|g", gcd),
    Op::binary("|N", int_nth_root, Image::Nonnegative),
    Op::binary("|l", lcm),
    Op::unary("|p", is_prime, Image::Boolean),
    Op::unary("|q", int_sqrt, Image::Nonnegative),

    Op::unary(":~", set_interior, Image(-1, INT64_MAX)),
    Op::binary(":!", coprime, Image::Boolean),
    Op::binary(":-", abs_diff, Image::Nonnegative),
    Op::binary(":@", get_bit, Image::Boolean),
    Op::binary(":[", unset_bit),
    Op::binary(":]", set_bit),
    Op::binary("::", toggle_bit),
    Op::binary(":/", multiplicity, Image::Nonnegative),
    Op::unary(":+", sign, Image::Sign),
    Op::unary(":1", popcount, Image::Nonnegative),
    Op::unary(":2", floor_log_2),
    Op::unary(":A", floor_log_10),
    // Op::ternary(":b", between, Image::Boolean),
    // Op::ternary(":c", clamp),
    Op::unary(":C", catalan, Image::Positive),
    Op::unary(":g", low_bit, Image::Nonnegative),
    Op::unary(":G", high_bit, Image::Nonnegative),
    Op{.name = ":J", .op = square_two, .image = Image::Nonnegative},
    Op::binary(":m", next_multiple),
    Op::binary(":N", is_power, Image::Boolean),
    Op::unary(":p", last_prime),
    Op::unary(":P", next_prime),
    Op::unary(":t", totient, Image::Positive),

    // Logic
    Op::unary("!", logical_not, Image::Boolean),
    Op::binary("<", less, Image::Boolean),
    Op::binary(">", greater, Image::Boolean),
    Op::binary("=", equal, Image::Boolean),

    // Registers
    // Op("x", x, 1),
    // Op{.name = "X", .op = X, .image = Image::None},
    // Op("y", y, 1),
    // Op{.name = "Y", .op = Y, .image = Image::None},

    // Constants
    Op::push("VB", 0x100),
    Op::push("Vk", 1000),
    Op::push("Vm", 0x7ffffffff),
    Op::push("VM", 1000000),
    Op::push("Vu", 0x100000000),

    // Op("10", push_one_zero, 2, true, Image(0, 0)),

    // Macros
    // Op::unary("E|+", digit_sum, Image::Nonnegative),
    // Op::unary("E:*", digit_product, Image::Nonnegative),
    // Op::ternary("#s%", pow_mod),
    // Op::binary("|5s%", nth_fib_mod),
    // Op::ternary("|Cs%", choose_mod),
    // Op::binary("|Fs%", factorial_mod),
    // Op::binary(":Cs%", catalan_mod),
};

static size_t NUM_OPS = std::size(OPS);


static_assert(MAX_LENGTH >= 1, "MAX_LENGTH must be at least 1");
static_assert(MAX_CACHE_LENGTH >= 0, "MAX_CACHE_LENGTH must be non-negative");
static_assert(MAX_LITERAL >= 10, "Digits 0..9 and A (10) are always enabled");
static_assert(MAX_LITERAL <= INT64_MAX,
    "MAX_LITERAL > INT64_MAX, this is not allowed as the calculations use int64_t");

#define NUM_INPUTS std::size(INPUTS)
static_assert(std::size(TARGETS) == NUM_INPUTS,
              "INPUTS length doesn't match TARGETS length");
static_assert(INITIAL_X.empty() || INITIAL_X.size() == NUM_INPUTS,
              "INITIAL_X must be empty or have one value per input");
static_assert(INITIAL_Y.empty() || INITIAL_Y.size() == NUM_INPUTS,
              "INITIAL_Y must be empty or have one value per input");

#define MAX_STACK (MAX_LENGTH + 1)
// The final length doesn't need caching and can do execs one at a time and compare to output
#define CACHE_LENGTH (MAX_CACHE_LENGTH < MAX_LENGTH ? MAX_CACHE_LENGTH : MAX_LENGTH - 1)
#define MIN_DFS (CACHE_LENGTH + 1)


static constexpr int64_t MIN_TARGET = std::ranges::min(TARGETS);
static constexpr int64_t MAX_TARGET = std::ranges::max(TARGETS);

static_assert(!MATCHER.monotonic || MATCHER.transform(MIN_TARGET) >= MATCHER.transform(MIN_VALUE),
    "MIN_VALUE bound makes at least one target unreachable");
static_assert(!MATCHER.monotonic || MATCHER.transform(MAX_TARGET) <= MATCHER.transform(MAX_VALUE),
    "MAX_VALUE bound makes at least one target unreachable");


#endif
