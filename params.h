#ifndef PARAMS_H
#define PARAMS_H

#include <stdint.h>
#include <array>
#include <string>
#include "ops.h"


#define MAX_LENGTH 8

// Cache prefixes up to this length before switching to DFS
#define MAX_CACHE_LENGTH 6

// Include literals where 0 <= n <= MAX_LITERAL
// Digits 0..9 and A (10) are always enabled
#define MAX_LITERAL 99

// Prime factorization will not be attempted on values above MAX_FACTOR
// Factorization *can* be done over the entire signed 64-bit range, but may be abysmally slow
#define MAX_FACTOR INT32_MAX


static constexpr int64_t INPUTS[] = {
    1, 2, 3, 4
};

static constexpr int64_t TARGETS[] = {
    4495, 2332880, 177910271, 5076503124
};

// If TARGETS is a bit vector, consider only boolean ops during DFS
// Ignored if TARGETS is not a bit vector
#define FINAL_BOOLEAN false


// Empty arrays give the register a default value of 10 for every input
// Example: static constexpr int64_t initial_x[] = {1, 2, 3, 4};
static constexpr std::array<int64_t, 0> initial_x = {};
static constexpr std::array<int64_t, 0> initial_y = {};

inline bool match_output(const int64_t actual, const int64_t target) {
    return actual == target;
}

static std::vector OPS = {
    // Stack
    Op("a", alter_stack, 0),
    Op("b", both_copy, 2),
    Op("c", copy, 1),
    Op("d", discard, -1),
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
    Op::unary("J", square),
    Op::unary("N", negate),
    Op::binary("t", min),
    Op::binary("T", max),
    Op::push("U", -1),

    Op("|%", divmod),
    Op::binary("|/", div_all),
    Op::binary("|<", shift_left),
    Op::binary("|>", shift_right),
    Op::unary("|1", parity_sign),
    Op::unary("|2", two_power),
    Op::unary("|5", nth_fib),
    // Op::unary("|6", nth_prime),
    Op::unary("|a", abs_value),
    Op::unary("|A", ten_power),
    Op::binary("|C", choose),
    Op::unary("|e", is_even, Op::ReturnType::Boolean),
    Op::unary("|F", factorial),
    Op::binary("|g", gcd),
    Op::binary("|N", int_nth_root),
    Op::binary("|l", lcm),
    // Op::unary("|p", is_prime, Op::ReturnType::Boolean),
    Op::unary("|q", int_sqrt),

    Op::unary(":~", set_interior),
    Op::binary(":!", coprime, Op::ReturnType::Boolean),
    Op::binary(":-", abs_diff),
    Op::binary(":@", get_bit, Op::ReturnType::Boolean),
    Op::binary(":[", unset_bit),
    Op::binary(":]", set_bit),
    Op::binary("::", toggle_bit),
    Op::binary(":/", multiplicity),
    Op::unary(":+", sign),
    Op::unary(":1", popcount),
    Op::unary(":2", floor_log_2),
    Op::unary(":A", floor_log_10),
    // Op::ternary(":b", between, Op::ReturnType::Boolean),
    // Op::ternary(":c", clamp),
    Op::unary(":C", catalan),
    Op::unary(":g", low_bit),
    Op::unary(":G", high_bit),
    Op(":J", square_two),
    Op::binary(":m", next_multiple),
    Op::binary(":N", is_power, Op::ReturnType::Boolean),
    // Op::unary(":p", last_prime),
    // Op::unary(":P", next_prime),
    // Op::unary(":t", totient),

    // Logic
    Op::unary("!", logical_not, Op::ReturnType::Boolean),
    Op::binary("<", less, Op::ReturnType::Boolean),
    Op::binary(">", greater, Op::ReturnType::Boolean),
    Op::binary("=", equal, Op::ReturnType::Boolean),

    // Registers
    // Op("x", x, 1),
    // Op{.name = "X", .op = X, .return_type = Op::ReturnType::None},
    // Op("y", y, 1),
    // Op{.name = "Y", .op = Y, .return_type = Op::ReturnType::None},

    // Constants
    Op::push("VB", 0x100),
    Op::push("VM", 1000000),
    Op::push("Vk", 1000),
    Op::push("Vm", 0x7ffffffff),
    Op::push("Vu", 0x100000000),

    Op("10", push_one_zero, 2, true),

    // Macros
    // Op::unary("E|+", digit_sum),
    // Op::unary("E:*", digit_product),
    // Op::ternary("#s%", pow_mod),
    // Op::binary("|5s%", nth_fib_mod),
    // Op::ternary("|Cs%", choose_mod),
    // Op::binary("|Fs%", factorial_mod),
    // Op::binary(":Cs%", catalan_mod),
};

inline size_t NUM_OPS = std::size(OPS);


static_assert(MAX_LENGTH >= 1, "MAX_LENGTH must be at least 1");
static_assert(MAX_CACHE_LENGTH >= 0, "MAX_CACHE_LENGTH must be non-negative");
static_assert(MAX_LITERAL >= 10, "Digits 0..9 and A (10) are always enabled");
static_assert(MAX_LITERAL <= INT64_MAX,
    "MAX_LITERAL > INT64_MAX, this is not allowed as the calculations use int64_t");

#define NUM_INPUTS std::size(INPUTS)
static_assert(std::size(TARGETS) == NUM_INPUTS,
              "Input array length doesn't match target array length");
static_assert(initial_x.empty() || std::size(initial_x) == NUM_INPUTS,
              "initial_x must be empty or have one value per input");
static_assert(initial_y.empty() || std::size(initial_y) == NUM_INPUTS,
              "initial_y must be empty or have one value per input");

#define MAX_STACK (MAX_LENGTH + 1)
// The final length doesn't need caching and can do execs one at a time and compare to output
#define CACHE_LENGTH (MAX_CACHE_LENGTH < MAX_LENGTH ? MAX_CACHE_LENGTH : MAX_LENGTH - 1)
#define MIN_DFS (CACHE_LENGTH + 1)

inline bool IS_BOOLEAN = std::ranges::all_of(TARGETS, [](const int64_t target) {
        return match_output(0, target) || match_output(1, target);
    });


#endif
