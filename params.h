#ifndef PARAMS_H
#define PARAMS_H

#include <stdint.h>
#include <string>
#include "ops.h"

#define MAX_LENGTH 8

// Set to 0 for automatic worst-case
#define MAX_STACK 100
// Worst case is "cbbb..."
#if MAX_STACK == 0 || MAX_STACK > 2 * MAX_LENGTH
    #undef MAX_STACK
    #define MAX_STACK (2 * MAX_LENGTH)
#endif

// Int literals from 0..MAX_LITERAL inclusive
#define MAX_LITERAL 99


static constexpr int64_t inputs[] = {
    'I', 'V', 'X', 'L', 'C', 'D', 'M'
};

static constexpr int64_t targets[] = {
    1, 5, 10, 50, 100, 500, 1000
};

inline bool match_output(const int64_t actual, const int64_t target) {
    return actual == target;
}

static std::unordered_map<std::string, std::function<bool(State*)>> OPS = {
        {"!", unary(logical_not)},
        {"#", binary(pow_floor)},
        {"%", binary(mod)},
        {"*", binary(mul)},
        {"+", binary(add)},
        {"-", binary(sub)},
        {"/", binary(div_floor)},
        {"<", binary(less)},
        {"=", binary(equal)},
        {">", binary(greater)},
        {"H", unary(unhalve)},
        {"I", binary(bit_and)},
        {"J", unary(square)},
        {"M", binary(bit_or)},
        {"N", unary(negate)},
        {"O", tuck(1)},
        {"S", binary(bit_xor)},
        {"T", binary(max)},
        {"U", push(-1)},
        {"X", X},
        {"Y", Y},
        {"Z", tuck(0)},
        {"[", under},
        {"^", unary(inc)},
        {"a", alter_stack},
        {"b", both_copy},
        {"c", copy},
        {"d", discard},
        {"h", unary(halve)},
        {"n", next},
        {"s", swap},
        {"t", binary(min)},
        {"v", unary(dec)},
        {"x", x},
        {"y", y},

        {":!", binary(coprime)},
        {":+", unary(sign)},
        {":-", binary(abs_diff)},
        // {":/", binary(multiplicity)},
        {":!", unary(popcount)},
        {":2", unary(floor_log_2)},
        {"::", binary(toggle_bit)},
        {":@", binary(get_bit)},
        {":A", unary(floor_log_10)},
        // {":C", unary(catalan)},
        {":G", unary(high_bit)},
        {":J", square_two},
        {":N", binary(is_power)},
        // {":P", unary(next_prime)},
        {":[", binary(unset_bit)},
        {":]", binary(set_bit)},
        {":b", ternary(between)},
        {":c", ternary(clamp)},
        {":g", unary(low_bit)},
        {":m", binary(next_multiple)},
        // {":p", unary(last_prime)},
        // {":t", unary(totient)},
        {":~", unary(set_interior)},

        {"|%", divmod},
        // {"|/", binary(div_all)},
        {"|1", unary(parity_sign)},
        {"|2", unary(two_power)},
        {"|5", unary(nth_fib)},
        // {"|6", unary(nth_prime)},
        {"|<", binary(shift_left)},
        {"|>", binary(shift_right)},
        {"|A", unary(ten_power)},
        // {"|C", binary(choose)},
        {"|F", unary(factorial)},
        {"|a", unary(abs_value)},
        {"|e", unary(is_even)},
        {"|g", binary(gcd)},
        {"|l", binary(lcm)},
        {"|n", binary(int_nth_root)},
        // {"|p", unary(is_prime)},
        {"|q", unary(int_sqrt)},

        {"|d", depth},

        {"VB", push(0x100)},
        {"Vk", push(1000)},
        // {"Vm", push(0x7ffffffff)},
        // {"VM", push(1000000)},
        // {"Vu", push(0x100000000)}
    };


static_assert(MAX_LENGTH >= 1, "MAX_LENGTH must be at least 1");
static_assert(MAX_LITERAL <= INT64_MAX,
    "MAX_LITERAL > INT64_MAX, this is not allowed as the calculations use int64_t");

#define NUM_INPUTS std::size(inputs)
static_assert(std::size(targets) == NUM_INPUTS,
              "Input array length doesn't match target array length");

#define NUM_OPS (std::size(OPS))


#endif
