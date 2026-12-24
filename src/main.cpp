#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>
#include <chrono>
#include <memory>
#include <utility>
#include <vector>

#include <boost/unordered/unordered_flat_set.hpp>

#include "ops.h"
#include "params.h"
#include "primes.h"
#include "state.h"


static bool try_apply(const State &parent, const Op &op, const int min_depth, const int max_depth, State &child) {
    if (const int depth = parent.depth + op.depth_change; depth < min_depth || depth > max_depth) return false;

    child = parent;
    return op.op(&child);
}

static bool extend_node(const Node &parent, const Op &op, const int max_depth, Node &child) {
    // Is this a register store following a short literal?
    if (parent.op && parent.op->image.min == parent.op->image.max && parent.op->name.length() == 1 &&
        (op.name == "X" || op.name == "Y")) return false;

    for (size_t k = 0; k < NUM_TARGETS; k++) {
        // Does the op fail or deepen the stack too much?
        if (!try_apply(parent.states[k], op, 0, max_depth, child.states[k])) return false;

        // Did the op yield an out-of-range value?
        if (MIN_VALUE > child.states[k].top() || MAX_VALUE < child.states[k].top()) return false;

        // Does the op irrecoverably collapse distinct values?
        for (size_t j = 0; j < k; j++) {
            if (!CUSTOM_MATCHER && TARGETS[j] != TARGETS[k] && child.states[j] == child.states[k]) return false;
        }
    }

    child.parent = &parent;
    child.op = &op;
    return true;
}

static bool matches_after_op(const Node &parent, const Op &op) {
    State state;
    for (size_t k = 0; k < NUM_TARGETS; k++) {
        if (!try_apply(parent.states[k], op, 1, 1, state) || !state.matches_target(TARGETS[k])) {
            return false;
        }
    }
    return true;
}

#define LENGTH op.name.length()

// Indexed by name length and whether the op is numeric
static std::vector<Op> ALL_OPS[MAX_LENGTH + 1][2];
// Indexed by name length and the stack depth required to finish at depth 1
static std::vector<const Op *> FINAL_OPS[MAX_LENGTH + 1][MAX_STACK + 1];

static uint32_t total_ops = 0;
static int8_t max_depth_change = 0;

static Cache cache;
static boost::unordered_flat_set<const Node *, Node::Hash, Node::Equal> seen;

static const std::vector<Op> &ops_for(const Node &parent, const int length, const bool numeric) {
    const bool needs_space = numeric && parent.op && parent.op->is_numeric;
    return ALL_OPS[length - needs_space][numeric];
}


static void init() {
    // Always include "A"
    ALL_OPS[1][false].push_back(Op::push("A", 10));
    total_ops++;

    // Conditionally include "_"
    if constexpr (USE_CURRENT) {
        ALL_OPS[1][false].push_back(Op("_", current, 1));
        total_ops++;
    }

    // Build ops
    bool has_H = false;
    for (const Op &op : OPS) {
        if (LENGTH <= MAX_LENGTH) {
            ALL_OPS[LENGTH][op.is_numeric].push_back(op);
            total_ops++;

            if (op.name == "H") has_H = true;
            if (op.depth_change < max_depth_change) max_depth_change = op.depth_change;
        }
    }

    // Always include 0..9
    for (int64_t literal = 0; literal <= 9; literal++) {
        ALL_OPS[1][true].push_back(Op::push(std::to_string(literal), literal, true));
        total_ops++;
    }

    // Build additional int literals
    for (int64_t literal = 11; literal <= MAX_LITERAL; literal++) {
        const Op op = Op::push(std::to_string(literal), literal, true);
        if (LENGTH > MAX_LENGTH) break;

        // Skip literals that can be made from H
        if (has_H && literal % 2 == 0 && (literal <= 20 ||
            (100 <= literal && literal <= 200) ||
            (1000 <= literal && literal <= 2000) ||
            (10000 <= literal && literal <= 20000) ||
            (100000 <= literal && literal <= 200000))
            ) continue;

        ALL_OPS[LENGTH][true].push_back(op);
        total_ops++;
    }

    // Build FINAL_OPS (for use in the last length)
    for (int length = 1; length <= MAX_LENGTH; length++) {
        for (const Op &op : ALL_OPS[length][false]) {
            // Assumes that all positive depth_changes are constants or duplicates like "x" or "c"
            if (op.depth_change > 0 || op.image == Image::None) continue;

            // Don't consider ops which cannot reach the target
            if (!CUSTOM_MATCHER && (MIN_TARGET < op.image.min || MAX_TARGET > op.image.max)) continue;

            if (FINAL_BOOLEAN && op.image != Image::Boolean) continue;

            if (const int starting_depth = 1 - op.depth_change; starting_depth <= MAX_STACK) {
                FINAL_OPS[length][starting_depth].push_back(&op);
            }
        }
    }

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

    // Initialise root
    Node *root = new Node();
    for (size_t i = 0; i < NUM_TARGETS; i++) {
        auto & [stack, depth, _, x, y] = root->states[i];

        for (const int64_t val : INITIAL_STACK) {
            stack[depth] = val;
            depth++;
        }

        if constexpr (!INPUTS.empty()) {
            stack[depth] = INPUTS[i];
            depth++;

            if constexpr (USE_CURRENT) _ = INPUTS[i];
        }

        if constexpr (!INITIAL_X.empty()) {
            x = INITIAL_X[i];
        }
        if constexpr (!INITIAL_Y.empty()) {
            y = INITIAL_Y[i];
        }
    }

    // Initialise hashset
    root->cache_hash();
    seen.insert(root);

    // Initialise cache
    cache[0].reserve(1);
    cache[0].emplace_back(root);
}

static void print_init() {
    printf("Mapping with %ld targets provided.\n", NUM_TARGETS);
    printf("Searching expressions up to length %d, caching up to length %d.\n", MAX_LENGTH, CACHE_LENGTH);
    printf("Intermediate stacks bounded to depth %d, with final target depth %d.\n", MAX_STACK, MAX_FINAL_DEPTH);
    putchar('\n');

    printf("%d ops enabled, including%s integer literals <= %d.\n", total_ops, USE_CURRENT ? " _ and" : "", MAX_LITERAL);
    printf(CUSTOM_MATCHER ? "Custom matcher is enabled.\n" : "");
    printf(FINAL_BOOLEAN ? "Only boolean ops will be tried at the end of DFS.\n" : "");
    putchar('\n');

    printf("Factorization enabled for values <= %ld.\n", MAX_FACTOR);
    printf("Intermediate values restricted to %ld <= x <= %ld.\n", MIN_VALUE, MAX_VALUE);
    putchar('\n');
    putchar('\n');
}


static void cache_level(const int n, const bool numeric, std::unique_ptr<Node> &child) {
    // Largest depth that can still be reduced to MAX_FINAL_DEPTH in the remaining characters
    const int max_depth = MAX_FINAL_DEPTH - (MAX_LENGTH - n) * max_depth_change;
    for (int op_length = 1; op_length <= n; op_length++) {
        // Skip if ALL_OPS is empty
        if (ALL_OPS[op_length][numeric].empty() && (!numeric || ALL_OPS[op_length - 1][true].empty())) continue;

        for (const auto &parent : cache[n - op_length]) {
            for (const Op &op : ops_for(*parent, op_length, numeric)) {
                if (!child) {
                    child = std::make_unique<Node>();
                }

                if (!extend_node(*parent, op, max_depth, *child)) continue;

                if (child->matches_targets()) child->print();

                // Already seen
                child->cache_hash();
                if (!seen.insert(child.get()).second) continue;

                // Add the child to its cache level
                cache[n].push_back(std::move(child));
            }
        }
    }
}

static void bfs() {
    using std::chrono::high_resolution_clock;

    // Reuse the candidate until it is accepted into the cache
    // to avoid having to allocate nodes that aren't used
    std::unique_ptr<Node> child;
    for (int n = 1; n <= CACHE_LENGTH; n++) {
        const auto start = high_resolution_clock::now();

        // Cache non-numeric endings first so they win equal length ties
        cache_level(n, false, child);
        cache_level(n, true, child);

        const std::chrono::duration<double, std::milli> duration = high_resolution_clock::now() - start;
        printf("Length %d: %zu expressions searched in %.03fms\n", n, cache[n].size(), duration.count());
    }
}


static void search_dfs(const Node &parent, const int remaining, const int min_op_length) {
    Node child;
    for (int op_length = min_op_length; op_length < remaining; op_length++) {
        const int next_remaining = remaining - op_length;
        const int max_depth = MAX_FINAL_DEPTH - next_remaining * max_depth_change;
        for (const bool numeric : {false, true}) {
            for (const Op &op : ops_for(parent, op_length, numeric)) {
                if (!extend_node(parent, op, max_depth, child)) continue;

                if (child.matches_targets()) child.print();
                search_dfs(child, next_remaining, 1);
            }
        }
    }

    // At the length limit do more optimisations
    for (const Op *op : FINAL_OPS[remaining][parent.states[0].depth]) {
        if (matches_after_op(parent, *op)) {
            child.parent = &parent;
            child.op = op;
            child.print();
        }
    }
}

static void dfs() {
    using std::chrono::high_resolution_clock;

    const auto start = high_resolution_clock::now();
    for (int n = CACHE_LENGTH; n >= 0; n--) {
        // Start dfs with the op length that first crosses the cache cutoff
        const int min_op_length = CACHE_LENGTH - n + 1;
        for (const auto &parent : cache[n]) {
            search_dfs(*parent, MAX_LENGTH - n, min_op_length);
        }
    }

    const std::chrono::duration<double, std::milli> duration = high_resolution_clock::now() - start;
    if constexpr (MIN_DFS < MAX_LENGTH) {
        printf("Length %d-%d: searched in %.03fms\n", MIN_DFS, MAX_LENGTH, duration.count());
    } else {
        printf("Length %d: search in %.03fms\n", MAX_LENGTH, duration.count());
    }
}


int main() {
    init();
    print_init();

    bfs();
    dfs();

    return EXIT_SUCCESS;
}
