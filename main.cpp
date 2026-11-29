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


static bool execute(State *state, const Op &op) {
    if (op.is_number) {
        return push(std::stoll(op.op))(state);
    }

    if (const auto it = DISPATCH.find(op.op); it != DISPATCH.end()) {
        return it->second(state);
    }
    return false;
}

static bool print_node(const Node *parent, const Op &op) {
    if (parent) {
        const bool was_number = print_node(parent->parent, parent->op);
        if (strcmp(op.op, "10") == 0) {
            putchar('A');
            return false;
        }

        if (was_number && op.is_number &&
            // 1 0 has no space between them
            (strcmp(parent->op.op, "1") != 0 || strcmp(op.op, "0") != 0)) {
            putchar(' ');
        }
        fputs(op.op, stdout);
        return op.is_number;
    }
    return false;
}

// Doesn't cache
// Executes one input at a time and compares each output to the target
static void search_final_level(const CacheLevel *cache, std::vector<Op> *opcodes) {
    State current_state;

    for (int op_length = 1; op_length <= MAX_LENGTH; op_length++) {
        std::vector<Op> &ops = opcodes[op_length];
        // Assumes that the output isn't a constant like [1, 1, 1, 1] etc.
        ops.erase(std::remove_if(ops.begin(), ops.end(), [](const Op &op) {
            return op.is_number;
        }), ops.end());

        const CacheLevel &parents = cache[MAX_LENGTH - op_length];
        for (size_t i = 0; i < parents.count; i++) {
            const Node *parent = parents.nodes[i];
            for (const Op &op : ops) {
                size_t k = 0;
                for (; k < NUM_INPUTS; k++) {
                    current_state = parent->states[k];
                    if (!execute(&current_state, op) || !matches_target(current_state, targets[k])) {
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

#define LENGTH strlen(op.op)


int main() {
    std::vector<Op> OPCODES[MAX_LENGTH + 1];

    // Build ops
    for (const char *name : OPS) {
        Op op;
        strcpy(op.op, name);
        op.is_number = false;
        if (LENGTH <= MAX_LENGTH) {
            OPCODES[LENGTH].push_back(op);
        }
    }

    // Build int literals
    for (int64_t literal = 0; literal <= MAX_LITERAL; literal++) {
        Op op;
        strcpy(op.op, std::to_string(literal).c_str());
        op.is_number = true;

        if (LENGTH > MAX_LENGTH) break;
        OPCODES[LENGTH].push_back(op);
    }

    CacheLevel cache[MAX_LENGTH] = {};

    // Initialise root
    Node *root = static_cast<Node*>(calloc(1, sizeof(Node)));
    if (!root) {
        return EXIT_FAILURE;
    }

    // Initialise root state
    for (size_t i = 0; i < NUM_INPUTS; i++) {
        root->states[i].depth = 1;
        root->states[i].stack[0] = inputs[i];
        root->states[i].x_init = false;
        root->states[i].y_init = false;
    }

    // Initialise cache
    cache[0].nodes = static_cast<Node**>(malloc(sizeof(Node*)));
    if (!cache[0].nodes) {
        free(root);
        return EXIT_FAILURE;
    }

    cache[0].nodes[0] = root;
    cache[0].count = 1;
    cache[0].capacity = 1;

    // Initialise hashset
    std::unordered_set<const State*, StatesHash, StatesEqual> seen;
    // TODO: make this estimate better (this is an upper bound)
    const double b = (NUM_OPS + MAX_LITERAL + 1);
    // 1 + b + b**2 + b**3 ...
    const size_t estimate = ceil((pow(b, MAX_LENGTH) - 1.0) / (b - 1.0));

    seen.reserve(estimate);
    seen.insert(root->states);

    int result = EXIT_SUCCESS;
    Node *child = nullptr;

    for (int n = 1; n < MAX_LENGTH; n++) {
        for (int op_length = 1; op_length <= n; op_length++) {
            const std::vector<Op> &ops = OPCODES[op_length];
            if (ops.empty()) continue;

            const CacheLevel *parents = &cache[n - op_length];
            for (size_t i = 0; i < parents->count; i++) {
                Node *parent = parents->nodes[i];

                for (const Op &op : ops) {
                    // Allocate the new node if needed
                    if (!child) {
                        child = new Node();
                        if (!child) {
                            result = EXIT_FAILURE;
                            goto cleanup;
                        }
                    }

                    // Initialise the child
                    *child = *parent;
                    child->parent = parent;
                    child->op = op;

                    // Execute op
                    size_t k = 0;
                    while (k < NUM_INPUTS && execute(&child->states[k], op)) {
                        k++;
                    }
                    // Reject the candidate if execution fails on any input
                    if (k < NUM_INPUTS) {
                        continue;
                    }

                    if (matches_targets(child)) {
                        print_node(parent, op);
                        putchar('\n');
                    }

                    // Already seen
                    if (!seen.insert(child->states).second) {
                        continue;
                    }

                    CacheLevel *level = &cache[n];

                    // Grow the cache array if necessary
                    if (level->count == level->capacity) {
                        const size_t new_capacity = level->capacity ? level->capacity * 2 : 16;

                        Node **new_nodes = static_cast<Node**>(realloc(
                            level->nodes,
                            new_capacity * sizeof(Node*)
                        ));

                        if (!new_nodes) {
                            result = EXIT_FAILURE;
                            goto cleanup;
                        }

                        level->nodes = new_nodes;
                        level->capacity = new_capacity;
                    }

                    // Add the child to its cache level
                    level->nodes[level->count++] = child;
                    child = nullptr;
                }
            }
        }

        printf("Length %d done (%zu expressions)\n", n, cache[n].count);
    }

    search_final_level(cache, OPCODES);
    printf("Length %d done\n", MAX_LENGTH);

cleanup:
    free(child);
    // Free every node and cache array
    for (const CacheLevel &level : cache) {
        for (size_t i = 0; i < level.count; i++)
            free(level.nodes[i]);

        free(level.nodes);
    }

    return result;
}
