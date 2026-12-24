#include <algorithm>
#include <cmath>
#include <numeric>
#include "ops.h"
#include "primes.h"
#include "state.h"


const Image Image::None = Image(1, 0);
const Image Image::Boolean = Image(0, 1);
const Image Image::Sign = Image(-1, 1);

const Image Image::Positive = Image(1, INT64_MAX);
const Image Image::Nonnegative = Image(0, INT64_MAX);
const Image Image::Negative = Image(INT64_MIN, -1);
const Image Image::Nonpositive = Image(INT64_MIN, 0);


#define STACK state->stack
#define DEPTH state->depth

std::function<bool(State*)> push(const int64_t val) {
    return [val](State *state) {
        if (DEPTH + 1 > MAX_STACK) return false;

        STACK[DEPTH] = val;
        DEPTH += 1;
        return true;
    };
}


Op Op::push(const std::string &name, const int64_t val, const bool is_numeric) {
    return Op {
        .name = name,
        .op = ::push(val),
        .depth_change = 1,
        .is_numeric = is_numeric,
        .image = Image(val, val),
    };
}

Op Op::tuck(const std::string &name, const int64_t val) {
    return Op {
        .name = name,
        .op =[val](State *state) {
            if (DEPTH < 1 || DEPTH + 1 > MAX_STACK) return false;

            STACK[DEPTH] = STACK[DEPTH - 1];
            STACK[DEPTH - 1] = val;
            DEPTH += 1;
            return true;
        },
        .depth_change = 1,
        .image = Image::None,
    };
}

Op Op::unary(const std::string &name, bool (*op)(int64_t, int64_t&), const Image image) {
    return Op {
        .name = name,
        .op = [op](State *state) {
            if (DEPTH < 1) return false;

            int64_t result;
            if (!(*op)(STACK[DEPTH - 1], result)) return false;

            STACK[DEPTH - 1] = result;
            return true;
        },
        .depth_change = 0,
        .image = image,
    };
}

Op Op::binary(const std::string &name, bool (*op)(int64_t, int64_t, int64_t&), const Image image) {
    return Op {
        .name = name,
        .op = [op](State *state)
        {
            if (DEPTH < 2) return false;

            int64_t result;
            if (!(*op)(STACK[DEPTH - 2], STACK[DEPTH - 1], result)) return false;

            STACK[DEPTH - 2] = result;
            DEPTH -= 1;
            return true;
        },
        .depth_change = -1,
        .image = image,
    };
}

Op Op::ternary(const std::string &name, bool (*op)(int64_t, int64_t, int64_t, int64_t&), const Image image) {
    return Op {
        .name = name,
        .op = [op](State *state)
        {
            if (DEPTH < 3) return false;

            int64_t result;
            if (!(*op)(STACK[DEPTH - 3], STACK[DEPTH - 2], STACK[DEPTH - 1], result)) return false;

            STACK[DEPTH - 3] = result;
            DEPTH -= 2;
            return true;
        },
        .depth_change = -2,
        .image = image,
    };
}


bool current(State* state) {
    return push(state->_)(state);
}

bool alter_stack(State *state) {
    if (DEPTH < 3) return false;

    const int64_t t = STACK[DEPTH - 3];
    STACK[DEPTH - 3] = STACK[DEPTH - 2];
    STACK[DEPTH - 2] = STACK[DEPTH - 1];
    STACK[DEPTH - 1] = t;
    return true;
}

bool both_copy(State *state) {
    if (DEPTH < 2 || DEPTH + 2 > MAX_STACK) return false;

    STACK[DEPTH] = STACK[DEPTH - 2];
    STACK[DEPTH + 1] = STACK[DEPTH - 1];
    DEPTH += 2;
    return true;
}

bool copy(State *state) {
    if (DEPTH < 1 || DEPTH + 1 > MAX_STACK) return false;

    STACK[DEPTH] = STACK[DEPTH - 1];
    DEPTH += 1;
    return true;
}

bool discard(State *state) {
    if (DEPTH < 1) return false;

    DEPTH -= 1;
    return true;
}

bool next(State *state) {
    if (DEPTH < 2 || DEPTH + 1 > MAX_STACK) return false;

    STACK[DEPTH] = STACK[DEPTH - 2];
    DEPTH += 1;
    return true;
}

bool under(State *state) {
    if (DEPTH < 2 || DEPTH + 1 > MAX_STACK) return false;

    STACK[DEPTH] = STACK[DEPTH - 1];
    STACK[DEPTH - 1] = STACK[DEPTH - 2];
    DEPTH += 1;
    return true;
}

bool swap(State *state) {
    if (DEPTH < 2) return false;

    const int64_t t = STACK[DEPTH - 1];
    STACK[DEPTH - 1] = STACK[DEPTH - 2];
    STACK[DEPTH - 2] = t;
    return true;
}


bool add(const int64_t a, const int64_t b, int64_t &result) {
    result = a + b;
    return true;
}

bool sub(const int64_t a, const int64_t b, int64_t &result) {
    result = a - b;
    return true;
}

bool mul(const int64_t a, const int64_t b, int64_t &result) {
    result = a * b;
    return true;
}

bool div_floor(const int64_t a, const int64_t b, int64_t &result) {
    if (b == 0 || (a == INT64_MIN && b == -1)) return false;

    result = a / b;
    if ((a < 0) != (b < 0) && a % b != 0) --result;
    return true;
}

bool mod(const int64_t a, const int64_t b, int64_t &result) {
    if (b == 0) {
        result = a;
        return true;
    }

    // Handle a == INT64_MIN case
    result = b == -1 ? 0 : a % b;

    if (result < 0) {
        if (b < INT64_MIN - result) return false;
        result += b;
        // TODO: switch above to this once fix gets merged
        // // result += std::abs(b); without having to call overflow-checking abs
        // result = b < 0 ? result - b : result + b;
    }
    return true;
}

bool pow_floor(const int64_t a, const int64_t b, int64_t &result) {
    if (b > 0 && (b > MAX_POWER || std::abs(a) > MAX_POWER_BASE[b - 1])) return false;

    return pow_mod(a, b, 0, result);
}

bool inc(const int64_t a, int64_t &result) {
    result = a + 1;
    return true;
}

bool dec(const int64_t a, int64_t &result) {
    result = a - 1;
    return true;
}

bool halve(const int64_t a, int64_t &result) {
    return div_floor(a, 2, result);
}

bool unhalve(const int64_t a, int64_t &result) {
    result = a * 2;
    return true;
}

bool bit_and(const int64_t a, const int64_t b, int64_t &result) {
    result = a & b;
    return true;
}

bool bit_or(const int64_t a, const int64_t b, int64_t &result) {
    result = a | b;
    return true;
}

bool bit_xor(const int64_t a, const int64_t b, int64_t &result) {
    result = a ^ b;
    return true;
}

bool square(const int64_t a, int64_t &result) {
    if (a > INT32_MAX || a <= INT32_MIN) return false;

    result = a * a;
    return true;
}

bool negate(const int64_t a, int64_t &result) {
    result = -a;
    return true;
}

bool abs_value(const int64_t a, int64_t &result) {
    if (a == INT64_MIN) return false;

    result = std::abs(a);
    return true;
}

bool min(const int64_t a, const int64_t b, int64_t &result) {
    result = std::min(a, b);
    return true;
}

bool max(const int64_t a, const int64_t b, int64_t &result) {
    result = std::max(a, b);
    return true;
}


static bool miller_rabin(const int64_t a) {
    int64_t d = a / ((a - 1) & (1 - a));

    int64_t y;
    for (const int64_t x : {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37}) {
        if (!pow_mod(x, d, a, y)) __builtin_unreachable();
        if (y == 1) return true;

        while (d < a) {
            if (y == a - 1) return true;
            y = y * y % a;
            d *= 2;
        }
    }

    return false;
}

static int64_t prime_factor(int64_t a) {
    int64_t x = 2;
    int64_t y = 2;
    int64_t d = 1;

    // Trivial primes
    if (PRIMES_SET.contains(a)) return a;

    for (const int64_t p : PRIMES_VEC) {
        if (a % p == 0) {
            return p;
        }

        if (p > a / p) {
            goto is_prime;
        }
    }

    // Miller-Rabin primality
    if (miller_rabin(a)) {
        goto is_prime;
    }

    // Pollard rho
    for (int64_t b = 1; b <= a; b++) {
        auto g = [a, b](const int64_t n){return (n * n + b) % a;};

        while (d == 1) {
            x = g(x);
            y = g(g(y));
            d = std::gcd(std::abs(x - y), a);
        }

        if (d < a) return prime_factor(d);
    }

    is_prime:
    PRIMES_SET.insert(a);
    return a;
}

static bool primality(const int64_t a) {
    return a > 1 && prime_factor(a) == a;
}


bool div_all(int64_t a, int64_t b, int64_t &result) {
    b = std::abs(b);

    if (a == 0 || b == 0 || b == 1) {
        result = a;
        return true;
    }

    while (a % b == 0) {
        a /= b;
    }

    result = a;
    return true;
}

bool shift_left(const int64_t a, const int64_t b, int64_t &result) {
    if (std::abs(b) > 63) return false;

    result = b >= 0 ? a * (1 << b) : a / (1 << -b);
    return true;
}

bool shift_right(const int64_t a, const int64_t b, int64_t &result) {
    if (std::abs(b) > 63) return false;

    result = b >= 0 ? a / (1 << b) : a * (1 << -b);
    return true;
}

bool parity_sign(const int64_t a, int64_t &result) {
    result = a % 2 ? -1 : 1;
    return true;
}

bool two_power(const int64_t a, int64_t &result) {
    return pow_floor(2, a, result);
}

bool nth_fib(const int64_t a, int64_t &result) {
    if (a > 25 || a < -27) return false;
    return nth_fib_mod(a, 0, result);
}

bool nth_prime(int64_t a, int64_t &result) {
    if (a < 0) {
        if (!nth_prime(-1 - a, result)) return false;
        result = -result;
        return true;
    }

    if (a < static_cast<int64_t>(N_PRIMES)) {
        result = PRIMES_VEC[a];
        return true;
    }

    // Timeout on code.golf
    if (a > 300000) return false;

    result = PRIMES_VEC.back();
    for (; a >= static_cast<int64_t>(N_PRIMES); a--) {
        if (!next_prime(result + 2, result)) return false;
        ADD_PRIME(result);
    }
    return true;
}

bool ten_power(const int64_t a, int64_t &result) {
    return pow_floor(10, a, result);
}

bool choose(const int64_t a, const int64_t b, int64_t &result) {
    if (1 <= b && b <= a && std::pow(static_cast<long double>(a) / b, b) > INT64_MAX) return false;
    return choose_mod(a, b, 0, result) && result >= 0;
}

bool is_even(const int64_t a, int64_t &result) {
    result = a % 2 ? 0 : 1;
    return true;
}

bool factorial(const int64_t a, int64_t& result) {
    if (a > 20) return false;
    return factorial_mod(a, 0, result);
}

bool gcd(const int64_t a, const int64_t b, int64_t &result) {
    if (a == INT64_MIN || b == INT64_MIN) return false;

    result = std::gcd(a, b);
    return true;
}

bool lcm(int64_t a, int64_t b, int64_t &result) {
    if (a == 0 || b == 0) {
        result = 0;
        return true;
    }

    if (!abs_value(a, a)) return false;
    if (!abs_value(b, b)) return false;

    gcd(a, b, result);
    const int64_t reduced = a / result;
    if (reduced > INT64_MAX / b) return false;

    result = reduced * b;
    return true;
}

bool int_nth_root(const int64_t a, int64_t b, int64_t &result) {
    if (b < 1) b = 1;
    result = std::floor(std::pow(std::abs(a), 1 / static_cast<long double>(b)));
    return true;
}

bool is_prime(int64_t a, int64_t &result) {
    a = std::abs(a);
    if (a > MAX_FACTOR) return false;

    result = primality(a);
    return true;
}

bool int_sqrt(const int64_t a, int64_t &result) {
    result = std::floor(std::sqrt(std::abs(a)));
    return true;
}

bool set_interior(const int64_t a, int64_t &result) {
    if (a < 0) {
        result = -1;
    } else {
        high_bit(a, result);
        result = 2 * result - 1;
    }
    return true;
}

bool coprime(const int64_t a, const int64_t b, int64_t &result) {
    if (!gcd(a, b, result)) return false;

    result = result == 1;
    return true;
}

bool abs_diff(const int64_t a, const int64_t b, int64_t &result) {
    result = std::abs(a - b);
    return true;
}

bool get_bit(const int64_t a, const int64_t b, int64_t &result) {
    if (std::abs(b) > 63) return false;

    result = (a >> b) & 1;
    return true;
}

bool unset_bit(const int64_t a, const int64_t b, int64_t &result) {
    if (std::abs(b) > 63) return false;

    result = a & ~(1 << b);
    return true;
}

bool set_bit(const int64_t a, const int64_t b, int64_t &result) {
    if (std::abs(b) > 63) return false;

    result = a | (1 << b);
    return true;
}

bool toggle_bit(const int64_t a, const int64_t b, int64_t &result) {
    if (std::abs(b) > 63) return false;

    result = a ^ (1 << b);
    return true;
}

bool multiplicity(int64_t a, int64_t b, int64_t &result) {
    b = std::abs(b);

    // Infinity in interpreter
    if (a == 0) return false;

    // Timeout in interpreter
    if (b == 1) return false;

    result = 0;
    if (b != 0) {
        while (a % b == 0) {
            a /= b;
            result += 1;
        }
    }

    return true;
}

bool sign(const int64_t a, int64_t &result) {
    result = a == 0 ? 0 : (a > 0 ? 1 : -1);
    return true;
}

bool popcount(const int64_t a, int64_t &result) {
    result = std::popcount(static_cast<uint64_t>(std::abs(a)));
    return true;
}

bool floor_log_2(const int64_t a, int64_t &result) {
    if (a == 0) return false;

    result = std::bit_width(static_cast<uint64_t>(std::abs(a))) - 1;
    return true;
}

bool floor_log_10(const int64_t a, int64_t &result) {
    if (a == 0) return false;

    result = std::floor(std::log10(std::abs(a)));
    return true;
}

bool between(const int64_t a, const int64_t b, const int64_t c, int64_t &result) {
    result = b <= a && a < c;
    return true;
}

bool clamp(const int64_t a, const int64_t b, const int64_t c, int64_t &result) {
    result = std::min(std::max(a, b), c);
    return true;
}

bool catalan(const int64_t a, int64_t &result) {
    if (a > 25) return false;
    return catalan_mod(a, 0, result);
}

bool low_bit(int64_t a, int64_t &result) {
    a = std::abs(a);
    result = a & -a;
    return true;
}

bool high_bit(const int64_t a, int64_t &result) {
    result = floor_log_2(a, result) ? 1 << result : 0;
    return true;
}

bool next_multiple(const int64_t a, int64_t b, int64_t &result) {
    if (b == 0) return false;

    b = std::abs(b);
    result = std::ceil(static_cast<long double>(a) / b) * b; 
    return true;
}

bool is_power(const int64_t a, const int64_t b, int64_t &result) {
    int64_t second_result;
    if (!int_nth_root(a, b, second_result)) return false;

    result = a == static_cast<int64_t>(std::pow(second_result, b));
    return true;
}

bool next_prime(int64_t a, int64_t &result) {
    if (a < -MAX_FACTOR || a > MAX_FACTOR) return false;

    if (a < 0) {
        last_prime(1 - a, result);
        result = -result;
        return true;
    }

    if (const auto it = std::ranges::lower_bound(PRIMES_VEC, a); it != PRIMES_END) {
        result = *it;
        return true;
    }

    a += ~a%2;
    while (a < MAX_FACTOR) {
        if (primality(a)) {
            result = a;
            return true;
        }
        a += 2;
    }
    return false;
}

bool last_prime(int64_t a, int64_t &result) {
    if (a < -MAX_FACTOR || a > MAX_FACTOR) return false;

    if (a < 0) {
        next_prime(1 - a, result);
        result = -result;
        return true;
    }

    if (a <= 2) {
        result = -2;
        return true;
    }

    a += ~a%2;
    while (a > PRIMES_VEC.back()) {
        a -= 2;
        if (primality(a)) {
            result = a;
            return true;
        }
    }

    result = *(std::ranges::lower_bound(PRIMES_VEC, a) - 1);
    return true;
}

bool totient(int64_t a, int64_t &result) {
    if (a == 0) return false;

    a = std::abs(a);
    if (a > MAX_FACTOR) return false;

    result = 1;
    while (a > 1) {
        const int64_t p = prime_factor(a);
        result *= p - 1;
        a /= p;

        while (a % p == 0) {
            result *= p;
            a /= p;
        }
    }

    return true;
}


bool logical_not(const int64_t a, int64_t &result) {
    result = !a;
    return true;
}

bool less(const int64_t a, const int64_t b, int64_t &result) {
    result = a < b;
    return true;
}

bool greater(const int64_t a, const int64_t b, int64_t &result) {
    result = a > b;
    return true;
}

bool equal(const int64_t a, const int64_t b, int64_t &result) {
    result = a == b;
    return true;
}


bool digit_sum(int64_t a, int64_t &result) {
    a = std::abs(a);
    result = 0;

    while (a) {
        result += a % 10;
        a /= 10;
    }

    return true;
}

bool digit_product(int64_t a, int64_t &result) {
    a = std::abs(a);
    result = 0;

    while (a) {
        result *= a % 10;
        a /= 10;
    }

    return true;
}

bool radical(int64_t a, int64_t &result) {
    a = std::abs(a);
    result = 1;

    while (a > 1) {
        const int64_t p = prime_factor(a);
        result *= p;

        while (a % p == 0) {
            a /= p;
        }
    }

    return true;
}

bool pow_mod(int64_t a, int64_t b, const int64_t m, int64_t &result) {
    const int64_t t = m != 1 && m != -1;

    if (a == 0) {
        if (b < 0) return false;
        if (b == 0) result = t;
        if (b > 0) result = 0;

    } else {
        if (b < 0) {
            result = 0;
            return true;
        }
        if (a == 1) {
            result = t;
            return true;
        }
        if (a == -1) {
            result = a % 2 ? -t : t;
            return true;
        }

        result = 1;
        while (b) {
            if (b & 1) {
                result *= a;
                if (m != 0) result %= m;
            }

            b >>= 1;
            a *= a;
        }
    }

    return true;
}

bool nth_fib_mod(int64_t a, const int64_t m, int64_t &result) {
    if (a == -1) {
        result = 0;
        return true;
    }

    if (a < -1) {
        nth_fib_mod(-2 - a, m, result);
        result *= a % 2 ? -1 : 1;
        if (m != 0) result %= m;
        return true;
    }

    int64_t n = 1;
    result = 1;
    for (; a > 0; a--) {
        n = result - n;
        result += n;

        if (m != 0) {
            n %= m;
            result %= m;
        }
    }

    return true;
}

bool choose_mod(const int64_t a, int64_t b, const int64_t m, int64_t &result) {
    if (a < 0 || b < 0 || b > a) {
        result = 0;
    } else {
        if (b < a / 2) b = a - b;

        result = 1;
        for (int64_t j = 1; j <= a - b; j++) {
            result = result * (b + j) / j;
            if (m != 0) result %= m;
        }
    }

    return true;
}

bool factorial_mod(const int64_t a, const int64_t m, int64_t& result) {
    if (a < 0) return false;

    result = 1;
    for (int64_t k = 2; k <= a; k++) {
        result *= k;
        if (m != 0) result %= m;
    }

    return true;
}

bool catalan_mod(const int64_t a, const int64_t m, int64_t& result) {
    if (a < 0) {
        result = 0;
    } else {
        result = 1;
        for (int64_t k = 2; k <= a + 1; k++) {
            result = 4 * result - 6 * result / k;
            if (m != 0) result %= m;
        }
    }

    return true;
}


bool divmod(State *state) {
    if (DEPTH < 2) return false;

    const int64_t dividend = STACK[DEPTH - 2];
    const int64_t divisor = STACK[DEPTH - 1];
    int64_t quotient;
    int64_t remainder;

    if (!div_floor(dividend, divisor, quotient)) return false;
    if (!mod(dividend, divisor, remainder)) return false;

    STACK[DEPTH - 2] = quotient;
    STACK[DEPTH - 1] = remainder;
    return true;
}

bool square_two(State *state) {
    if (DEPTH < 2) return false;

    int64_t lower;
    int64_t upper;

    if (!square(STACK[DEPTH - 2], lower)) return false;
    if (!square(STACK[DEPTH - 1], upper)) return false;

    STACK[DEPTH - 2] = lower;
    STACK[DEPTH - 1] = upper;
    return true;
}


bool x(State* state) {
    return push(state->x)(state);
}

bool X(State* state) {
    if (DEPTH < 1) return false;

    state->x = STACK[DEPTH - 1];
    return true;
}

bool y(State* state) {
    return push(state->y)(state);
}

bool Y(State* state) {
    if (DEPTH < 1) return false;

    state->y = STACK[DEPTH - 1];
    return true;
}


bool push_one_zero(State *state) {
    if (DEPTH + 2 > MAX_STACK) return false;

    STACK[DEPTH] = 1;
    STACK[DEPTH + 1] = 0;
    DEPTH += 2;
    return true;
}


#undef STACK
#undef DEPTH
