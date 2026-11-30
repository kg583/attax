#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>
#include <unordered_set>
#include <vector>

#include "ops.h"
#include "params.h"
#include "state.h"


static bool print_node(const Node *parent, const Op &op) {
    if (parent) {
        const bool was_number = print_node(parent->parent, parent->op);
        if (strcmp(op.name, "10") == 0) {
            putchar('A');
            return false;
        }

        if (was_number && op.is_number &&
            // 1 0 has no space between them
            (strcmp(parent->op.name, "1") != 0 || strcmp(op.name, "0") != 0)) {
            putchar(' ');
        }
        fputs(op.name, stdout);
        return op.is_number;
    }
    return false;
}

// Doesn't cache
// Executes one input at a time and compares each output to the target
static void search_final_level(const Cache *cache, std::vector<Op> *opcodes) {
    for (int op_length = 1; op_length <= MAX_LENGTH; op_length++) {
        std::vector<Op> &ops = opcodes[op_length];
        // Assumes that the output isn't a constant like [1, 1, 1, 1] etc.
        ops.erase(std::remove_if(ops.begin(), ops.end(), [](const Op &op) {
            return op.is_number;
        }), ops.end());

        for (const Node *parent : (*cache)[MAX_LENGTH - op_length]) {
            for (const Op &op : ops) {
                size_t k = 0;
                for (; k < NUM_INPUTS; k++) {
                    State state = parent->states[k];
                    if (!op.op(&state) || !state.matches_target(targets[k])) {
                        break;
                    }
                }
                if (k == NUM_INPUTS) {
                    print_node(parent, op);
                    putchar('\n');
                }
            }
        }
    }
}

#define LENGTH strlen(op.name)


int main() {
    std::vector<Op> OPCODES[MAX_LENGTH + 1];

    // Build ops
    for (const auto & [fst, snd] : OPS) {
        Op op;
        strcpy(op.name, fst.c_str());
        op.op = snd;
        op.is_number = false;

        if (LENGTH <= MAX_LENGTH) {
            OPCODES[LENGTH].push_back(op);
        }
    }

    // Build int literals
    for (int64_t literal = 0; literal <= MAX_LITERAL; literal++) {
        Op op;
        strcpy(op.name, std::to_string(literal).c_str());
        op.op = push(literal);
        op.is_number = true;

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
    // TODO: make this estimate better (this is an upper bound)
    const double b = (NUM_OPS + MAX_LITERAL + 1);
    // 1 + b + b**2 + b**3 ...
    const size_t estimate = ceil((pow(b, MAX_LENGTH) - 1.0) / (b - 1.0));

    // seen.reserve(estimate);
    seen.insert(root->states);

    for (int n = 1; n < MAX_LENGTH; n++) {
        for (int op_length = 1; op_length <= n; op_length++) {
            const std::vector<Op> &ops = OPCODES[op_length];
            if (ops.empty()) continue;

            for (Node *parent : cache[n - op_length]) {
                for (const Op &op : ops) {
                    Node *child = new Node();

                    // Initialise the child
                    *child = *parent;
                    child->parent = parent;
                    child->op = op;

                    // Execute op
                    size_t k = 0;
                    while (k < NUM_INPUTS && op.op(&child->states[k])) {
                        k++;
                    }
                    // Reject the candidate if execution fails on any input
                    if (k < NUM_INPUTS) {
                        continue;
                    }

                    if (child->matches_targets()) {
                        print_node(parent, op);
                        putchar('\n');
                    }

                    // Already seen
                    if (!seen.insert(child->states).second) {
                        continue;
                    }

                    // Add the child to its cache level
                    cache[n].push_back(child);
                }
            }
        }

        printf("Length %d done (%zu expressions)\n", n, cache[n].size());
    }

    search_final_level(&cache, OPCODES);
    printf("Length %d done\n", MAX_LENGTH);

    return EXIT_SUCCESS;
}
