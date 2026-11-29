#ifndef DEFS_H
#define DEFS_H

#include <stdint.h>
#include <functional>
#include <string>
#include "state.h"


bool add(int64_t a, int64_t b, int64_t &result);
bool sub(int64_t a, int64_t b, int64_t &result);
bool mul(int64_t a, int64_t b, int64_t &result);
bool div_floor(int64_t a, int64_t b, int64_t &result);
bool mod(int64_t a, int64_t b, int64_t &result);
bool pow_floor(int64_t a, int64_t b, int64_t &result);
bool inc(int64_t a, int64_t &result);
bool dec(int64_t a, int64_t &result);
bool halve(int64_t a, int64_t &result);
bool unhalve(int64_t a, int64_t &result);
bool bit_and(int64_t a, int64_t b, int64_t &result);
bool bit_or(int64_t a, int64_t b, int64_t &result);
bool bit_xor(int64_t a, int64_t b, int64_t &result);
bool square(int64_t a, int64_t &result);
bool negate(int64_t a, int64_t &result);
bool abs_value(int64_t a, int64_t &result);
bool min(int64_t a, int64_t b, int64_t &result);
bool max(int64_t a, int64_t b, int64_t &result);

bool logical_not(int64_t a, int64_t &result);
bool less(int64_t a, int64_t b, int64_t &result);
bool greater(int64_t a, int64_t b, int64_t &result);
bool equal(int64_t a, int64_t b, int64_t &result);

bool div_all(int64_t a, int64_t b, int64_t &result);
bool shift_left(int64_t a, int64_t b, int64_t &result);
bool shift_right(int64_t a, int64_t b, int64_t &result);
bool parity_sign(int64_t a, int64_t &result);
bool two_power(int64_t a, int64_t &result);
bool nth_fib(int64_t a, int64_t &result);
bool nth_prime(int64_t a, int64_t &result);
bool ten_power(int64_t a, int64_t &result);
bool choose(int64_t a, int64_t b, int64_t &result);
bool is_even(int64_t a, int64_t &result);
bool factorial(int64_t a, int64_t &result);
bool gcd(int64_t a, int64_t b, int64_t &result);
bool lcm(int64_t a, int64_t b, int64_t &result);
bool int_nth_root(int64_t a, int64_t b, int64_t &result);
bool is_prime(int64_t a, int64_t &result);
bool int_sqrt(int64_t a, int64_t &result);
bool set_interior(int64_t a, int64_t &result);
bool coprime(int64_t a, int64_t b, int64_t &result);
bool abs_diff(int64_t a, int64_t b, int64_t &result);
bool get_bit(int64_t a, int64_t b, int64_t &result);
bool unset_bit(int64_t a, int64_t b, int64_t &result);
bool set_bit(int64_t a, int64_t b, int64_t &result);
bool toggle_bit(int64_t a, int64_t b, int64_t &result);
bool multiplicity(int64_t a, int64_t b, int64_t &result);
bool sign(int64_t a, int64_t &result);
bool popcount(int64_t a, int64_t &result);
bool floor_log_2(int64_t a, int64_t &result);
bool floor_log_10(int64_t a, int64_t &result);
bool between(int64_t a, int64_t b, int64_t c, int64_t &result);
bool clamp(int64_t a, int64_t b, int64_t c, int64_t &result);
bool catalan(int64_t a, int64_t &result);
bool low_bit(int64_t a, int64_t &result);
bool high_bit(int64_t a, int64_t &result);

bool next_multiple(int64_t a, int64_t b, int64_t &result);
bool is_power(int64_t a, int64_t b, int64_t &result);
bool last_prime(int64_t a, int64_t &result);
bool next_prime(int64_t a, int64_t &result);
bool totient(int64_t a, int64_t &result);

bool pow_mod(int64_t a, int64_t b, int64_t m, int64_t &result);
bool nth_fib_mod(int64_t a, int64_t m, int64_t &result);
bool choose_mod(int64_t a, int64_t b, int64_t m, int64_t &result);
bool factorial_mod(int64_t a, int64_t m, int64_t &result);
bool catalan_mod(int64_t a, int64_t m, int64_t &result);


bool alter_stack(State *state);
bool both_copy(State *state);
bool copy(State *state);
bool discard(State *state);
bool next(State *state);
bool under(State *state);
bool swap(State *state);

std::function<bool(State*)> push(int64_t);
std::function<bool(State*)> tuck(int64_t);
std::function<bool(State*)> unary(bool(*)(int64_t, int64_t&));
std::function<bool(State*)> binary(bool(*)(int64_t, int64_t, int64_t&));
std::function<bool(State*)> ternary(bool(*)(int64_t, int64_t, int64_t, int64_t&));

bool X(State* state);
bool Y(State* state);
bool x(State* state);
bool y(State* state);

bool depth(State* state);

bool divmod(State *state);
bool square_two(State *state);


static std::unordered_map<std::string, std::function<bool(State*)>> DISPATCH = {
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
        {":/", binary(multiplicity)},
        {":!", unary(popcount)},
        {":2", unary(floor_log_2)},
        {"::", binary(toggle_bit)},
        {":@", binary(get_bit)},
        {":A", unary(floor_log_10)},
        {":C", unary(catalan)},
        {":G", unary(high_bit)},
        {":J", square_two},
        {":N", binary(is_power)},
        {":P", unary(next_prime)},
        {":[", binary(unset_bit)},
        {":]", binary(set_bit)},
        {":b", ternary(between)},
        {":c", ternary(clamp)},
        {":g", unary(low_bit)},
        {":m", binary(next_multiple)},
        {":p", unary(last_prime)},
        {":t", unary(totient)},
        {":~", unary(set_interior)},

        {"|%", divmod},
        {"|/", binary(div_all)},
        {"|1", unary(parity_sign)},
        {"|2", unary(two_power)},
        {"|5", unary(nth_fib)},
        {"|6", unary(nth_prime)},
        {"|<", binary(shift_left)},
        {"|>", binary(shift_right)},
        {"|A", unary(ten_power)},
        {"|C", binary(choose)},
        {"|F", unary(factorial)},
        {"|a", unary(abs_value)},
        {"|e", unary(is_even)},
        {"|g", binary(gcd)},
        {"|l", binary(lcm)},
        {"|n", binary(int_nth_root)},
        {"|p", unary(is_prime)},
        {"|q", unary(int_sqrt)},

        {"|d", depth},

        {"VB", push(0x100)},
        {"Vk", push(1000)},
        {"Vm", push(0x7ffffffff)},
        {"VM", push(1000000)},
        {"Vu", push(0x100000000)}
    };


#endif
