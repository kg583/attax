#ifndef PARAMS_H
#define PARAMS_H

#include <stdint.h>
#include <algorithm>
#include <string>
#include "ops.h"
#include "util.h"


/* Standard settings */

#define MAX_LENGTH 8

// Cache prefixes up to this length before switching to DFS
#define MAX_CACHE_LENGTH 6

// Include literals where 0 <= n <= MAX_LITERAL
// Digits 0..9 and A (10) are always enabled
#define MAX_LITERAL 99

static constexpr auto INPUTS = Array(
    1, 2, 3, 4
);

static constexpr auto TARGETS = Array(
    4495, 2332880, 177910271, 5076503124
);


/* Register settings */

// Whether _ is set to each input value
#define USE_CURRENT true

// Initial stack contents below each input
static constexpr auto INITIAL_STACK = Array();

// Initial register values for each input; leave empty for no initialization
// Example: static constexpr auto INITIAL_X = Array(1, 2, 3, 4);
static constexpr auto INITIAL_X = Array();
static constexpr auto INITIAL_Y = Array();


/* Matcher settings */

// Whether to use a custom matcher defined below
#define CUSTOM_MATCHER false

constexpr int64_t transform(int64_t val) {
    return val;
}

constexpr bool match(int64_t actual, int64_t target) {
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

// Use only boolean ops at the end of an expression during DFS (for boolean targets)
#define FINAL_BOOLEAN false

// The maximum depth of the stack at the end of an expression
// Any op which produces "junk" alongside a desired value can be replaced by one that doesn't
// Thus, there is not much reason to ever increase this, but you can if you want to
#define MAX_FINAL_DEPTH 1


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
    // Op::unary(":F:*", radical, Image::Positive),
    // Op::ternary("#s%", pow_mod),
    // Op::binary("|5s%", nth_fib_mod),
    // Op::ternary("|Cs%", choose_mod),
    // Op::binary("|Fs%", factorial_mod),
    // Op::binary(":Cs%", catalan_mod),
};


static_assert(MAX_LENGTH >= 1, "MAX_LENGTH must be at least 1");
static_assert(MAX_CACHE_LENGTH >= 0, "MAX_CACHE_LENGTH must be non-negative");
static_assert(MAX_LITERAL >= 10, "Digits 0..9 and A (10) are always enabled");
static_assert(MAX_LITERAL <= INT64_MAX, "MAX_LITERAL must be <= INT64_MAX");
static_assert(MAX_FACTOR >= 0, "MAX_FACTOR must be non-negative");
static_assert(MAX_FINAL_DEPTH >= 1, "MAX_FINAL_DEPTH must be at least 1");

#define NUM_TARGETS TARGETS.size()
static_assert(!TARGETS.empty(),
              "TARGETS cannot be empty");
static_assert(INPUTS.size() == NUM_TARGETS || INPUTS.empty(),
              "INPUTS length doesn't match TARGETS length");
static_assert(INITIAL_X.size() == NUM_TARGETS || INITIAL_X.empty(),
              "INITIAL_X must be empty or have one value per input");
static_assert(INITIAL_Y.size() == NUM_TARGETS || INITIAL_Y.empty(),
              "INITIAL_Y must be empty or have one value per input");
static_assert(!INPUTS.empty() || NUM_TARGETS == 1 || !INITIAL_X.empty() || !INITIAL_Y.empty(),
              "Initial state configuration is constant and cannot reach more than one target");

#define MAX_STACK (MAX_LENGTH + 1)
// The final length doesn't need caching and can do execs one at a time and compare to output
#define CACHE_LENGTH (MAX_CACHE_LENGTH < MAX_LENGTH ? MAX_CACHE_LENGTH : MAX_LENGTH - 1)
#define MIN_DFS (CACHE_LENGTH + 1)


static auto TRANSFORM = CUSTOM_MATCHER ? transform : [](int64_t val) { return val; };
static auto MATCH = CUSTOM_MATCHER ? match : [](int64_t actual, int64_t target) { return actual == target; };

static constexpr int64_t MIN_TARGET = std::ranges::min(TARGETS);
static constexpr int64_t MAX_TARGET = std::ranges::max(TARGETS);

static_assert(!CUSTOM_MATCHER || MIN_TARGET >= MIN_VALUE,
    "MIN_VALUE bound makes at least one target unreachable");
static_assert(!CUSTOM_MATCHER || MAX_TARGET <= MAX_VALUE,
    "MAX_VALUE bound makes at least one target unreachable");


#endif
