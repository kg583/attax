#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <chrono>
#include <unordered_set>
#include <utility>
#include <vector>

#include "ops.h"
#include "params.h"
#include "primes.h"
#include "search.h"
#include "state.h"


#define TRANSFORM ( [] (const int64_t val) { return val; } )
#define MATCH ( [] (const int64_t actual, const int64_t target) { return actual == target; } )

#define VEC(it) ( std::vector(it.begin(), it.end()) )


int main() {
    using std::chrono::high_resolution_clock;

    // Initialise primes
    PRIMES_SET.reserve(std::size(PRIMES_100K) * 2);
    PRIMES_VEC.reserve(std::size(PRIMES_100K) * 2);
    for (int64_t p : PRIMES_100K) {
        ADD_PRIME(p);
    }

    // Initialise exponentiation bounds
    for (int64_t i = 0; i < MAX_POWER; ++i) {
        int_nth_root(INT64_MAX, i + 1, MAX_POWER_BASE[i]);
    }

    // Initialize literals searcher
    const int max_literal_length = std::to_string(MAX_LITERAL).length();
    Searcher literals = Searcher(
        max_literal_length, max_literal_length - 2,
        MAX_LITERAL, {},
        {}, {},
        USE_CURRENT, {},
        {}, {},
        true,
        TRANSFORM,
        [] (const int64_t actual, const int64_t target) { return 10 < actual && actual <= MAX_LITERAL; },
        MIN_VALUE, MAX_VALUE,
        false
    );

    // Initialize main searcher
    Searcher main = Searcher(
        MAX_LENGTH, MAX_CACHE_LENGTH,
        MAX_LITERAL, std::unordered_set<int64_t>{},
        VEC(INPUTS), VEC(TARGETS),
        USE_CURRENT, VEC(INITIAL_STACK),
        VEC(INITIAL_X), VEC(INITIAL_Y),
        CUSTOM_MATCHER,
        CUSTOM_MATCHER ? transform : TRANSFORM,
        CUSTOM_MATCHER ? match : MATCH,
        MIN_VALUE, MAX_VALUE,
        FINAL_BOOLEAN
    );

    main.print_init();
    main.cache_search();
    main.dfs_search();

    return EXIT_SUCCESS;
}
