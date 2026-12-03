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

// Doesn't cache
// Executes one input at a time and compares each output to the target
static void search_final_level(const Cache *cache, std::vector<Op> *opcodes) {
    for (int op_length = 1; op_length <= MAX_LENGTH; op_length++) {
        std::vector<Op> &ops = opcodes[op_length];

        for (const auto &parent : (*cache)[MAX_LENGTH - op_length]) {
            for (const Op &op : ops) {
                if (op.is_numeric) continue;

                size_t k = 0;
                for (; k < NUM_INPUTS; k++) {
                    State state = parent->states[k];
                    if (state.depth + op.depth_change != 1
                        || op.op(&state)
                        || !state.matches_target(targets[k])) {
                        break;
                    }
                }
                if (k == NUM_INPUTS) {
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
        for (int op_length = 1; op_length <= n; op_length++) {
            const int remaining = MAX_LENGTH - n - op_length;
            const std::vector<Op> &ops = OPCODES[op_length];
            if (ops.empty()) continue;

            for (const auto &parent : cache[n - op_length]) {
                for (const Op &op : ops) {
                    if (!child) {
                        child = std::make_unique<Node>();
                    }

                    // Initialise the child
                    child->states = parent->states;
                    child->parent = parent.get();
                    child->op = &op;

                    // Execute op
                    size_t k = 0;
                    while (k < NUM_INPUTS &&
                        // Stack is left unexhaustible?
                        child->states[k].depth + op.depth_change + remaining * max_depth_change <= 1 &&
                        // Execution fails?
                        op.op(&child->states[k])) k++;

                    // Reject the candidate
                    if (k < NUM_INPUTS) {
                        continue;
                    }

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
