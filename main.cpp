#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>
#include <memory>
#include <unordered_set>
#include <utility>
#include <vector>

#include "ops.h"
#include "params.h"
#include "primes.h"
#include "state.h"


static bool print_node(const Node *parent, const Op *op) {
    if (parent) {
        const bool was_number = print_node(parent->parent, parent->op);
        if (was_number && op->is_numeric &&
            // 1 0 has no space between them
            (parent->op->name != "1" || op->name != "0")) {
            putchar(' ');
        }

        fputs(op->name.c_str(), stdout);
        return op->is_numeric;
    }
    return false;
}

static bool try_apply(const State &parent, const Op &op, const int min_depth, const int max_depth, State &child) {
    if (const int depth = parent.depth + op.depth_change; depth < min_depth || depth > max_depth) return false;

    child = parent;
    return op.op(&child);
}

static bool extend_node(const Node &parent, const Op &op, const int max_depth, Node &child) {
    for (size_t k = 0; k < NUM_INPUTS; k++) {
        if (!try_apply(parent.states[k], op, 0, max_depth, child.states[k])) return false;
    }

    child.parent = &parent;
    child.op = &op;
    return true;
}

static bool matches_after_op(const Node &parent, const Op &op) {
    if (op.is_numeric) return false;

    State state;
    for (size_t k = 0; k < NUM_INPUTS; k++) {
        if (!try_apply(parent.states[k], op, 1, 1, state) || !state.matches_target(targets[k])) {
            return false;
        }
    }
    return true;
}

// Doesn't cache
// Executes one input at a time and compares each output to the target
static void search_final_level(const Cache *cache, const std::vector<Op> *opcodes) {
    for (int op_length = 1; op_length <= MAX_LENGTH; op_length++) {
        const std::vector<Op> &ops = opcodes[op_length];

        for (const auto &parent : (*cache)[MAX_LENGTH - op_length]) {
            for (const Op &op : ops) {
                if (matches_after_op(*parent, op)) {
                    print_node(parent.get(), &op);
                    putchar('\n');
                }
            }
        }
    }
}

#define LENGTH op.name.length()


int main() {
    std::vector<Op> OPCODES[MAX_LENGTH + 1];
    int8_t max_depth_change = 0;

    // Build ops
    for (const Op &op : OPS) {
        if (LENGTH <= MAX_LENGTH) {
            OPCODES[LENGTH].push_back(op);
            if (op.depth_change < max_depth_change) max_depth_change = op.depth_change;
        }
    }

    // Build int literals
    for (int64_t literal = 0; literal <= MAX_LITERAL; literal++) {
        if (literal == 10) continue;

        Op op = {
            .name = std::to_string(literal),
            .op = push(literal),
            .depth_change = 1,
            .is_numeric = true
        };

        if (LENGTH > MAX_LENGTH) break;
        OPCODES[LENGTH].push_back(op);
    }

    // Initialise primes
    PRIMES_SET.reserve(std::size(PRIMES_100K) * 2);
    PRIMES_VEC.reserve(std::size(PRIMES_100K) * 2);
    for (int64_t p : PRIMES_100K) {
        ADD_PRIME(p);
    }

    // Initialise root
    Node *root = new Node();
    if (!root) {
        return EXIT_FAILURE;
    }

    // Initialise root state
    for (size_t i = 0; i < NUM_INPUTS; i++) {
        root->states[i].depth = 1;
        root->states[i].stack[0] = inputs[i];
    }

    // Initialise cache
    Cache cache;
    cache[0].reserve(1);
    cache[0].emplace_back(root);

    // Initialise hashset
    std::unordered_set<std::array<State, NUM_INPUTS>, State::Hash> seen;
    seen.insert(root->states);

    // Reuse the candidate until it is accepted into the cache
    // to avoid having to allocate nodes that aren't used
    std::unique_ptr<Node> child;
    for (int n = 1; n < MAX_LENGTH; n++) {
        // Largest depth that can still be reduced to one in the remaining characters
        const int max_depth = 1 - (MAX_LENGTH - n) * max_depth_change;
        for (int op_length = 1; op_length <= n; op_length++) {
            const std::vector<Op> &ops = OPCODES[op_length];
            if (ops.empty()) continue;

            for (const auto &parent : cache[n - op_length]) {
                for (const Op &op : ops) {
                    if (!child) {
                        child = std::make_unique<Node>();
                    }

                    if (!extend_node(*parent, op, max_depth, *child)) continue;

                    if (child->matches_targets()) {
                        print_node(parent.get(), &op);
                        putchar('\n');
                    }

                    // Already seen
                    if (!seen.insert(child->states).second) continue;

                    // Add the child to its cache level
                    cache[n].push_back(std::move(child));
                }
            }
        }

        printf("Length %d done (%zu expressions)\n", n, cache[n].size());
    }

    search_final_level(&cache, OPCODES);
    printf("Length %d done\n", MAX_LENGTH);

    return EXIT_SUCCESS;
}
