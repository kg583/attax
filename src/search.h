#ifndef SEARCH_H
#define SEARCH_H

#include <unordered_set>
#include <utility>
#include "params.h"
#include "state.h"


class Searcher {
    int max_depth_change = 0;
    int total_ops = 0;

    int max_depth(const int remaining) const {
        return 1 - remaining * max_depth_change;
    }

public:
    const int max_length;
    const int max_cache_length;

    const std::vector<int64_t> inputs;
    const std::vector<int64_t> targets;

    const bool use_current;
    const std::vector<int64_t> initial_stack;
    const std::vector<int64_t> initial_x;
    const std::vector<int64_t> initial_y;

    const bool custom_matcher;
    const std::function<bool(int64_t)> transform;
    const std::function<bool(int64_t, int64_t)> match;

    const int64_t min_value;
    const int64_t max_value;
    const bool final_boolean;

    [[nodiscard]]
    size_t num_inputs() const {
        return std::size(inputs);
    }

    [[nodiscard]]
    int cache_length() const {
        return max_cache_length < max_length ? max_cache_length : max_length - 1;
    }

    [[nodiscard]]
    int min_dfs() const {
        return cache_length() + 1;
    }

    // Indexed by name length and whether the op is numeric
    std::vector<Op> ops[MAX_LENGTH + 1][2];
    // Indexed by name length and the stack depth required to finish at depth 1
    std::vector<const Op *> final_ops[MAX_LENGTH + 1][MAX_STACK + 1];

    [[nodiscard]]
    const std::vector<Op> &ops_for(const Node &parent, const int length, const bool numeric) {
        const bool needs_space = numeric && parent.op && parent.op->is_numeric;
        return ops[length - needs_space][numeric];
    }


    std::vector<std::vector<std::unique_ptr<Node>>> cache;
    std::unordered_set<const Node *, Node::Hash, Node::Equal> seen;

    void match_after_op(const Node &parent, const Op *op) const {
        State state;
        for (size_t k = 0; k < num_inputs(); k++) {
            if (!state.try_op(parent.states[k], op, 1, 1) ||
                !state.matches_target(match, TARGETS[k])) return;
        }

        parent.print(op);
        putchar('\n');
    }

    [[nodiscard]]
    bool extend_node(const Node *parent, const Op *op, Node *child, const int min_depth, const int max_depth) const {
        // Is this a register store following a short literal?
        if (parent->op && parent->op->image.min == parent->op->image.max && parent->op->name.length() == 1 &&
            (op->name == "X" || op->name == "Y")) return false;

        for (size_t k = 0; k < num_inputs(); k++) {
            // Does the op fail or deepen the stack too much?
            if (!child->states[k].try_op(parent->states[k], op, min_depth, max_depth)) return false;

            // Did the op yield an out-of-range value?
            if (min_value > child->states[k].top() || max_value < child->states[k].top()) return false;

            // Does the op irrecoverably collapse distinct values?
            for (size_t j = 0; j < k; j++) {
                if (!custom_matcher && transform(TARGETS[j]) != transform(TARGETS[k]) &&
                    child->states[j] == child->states[k]) return false;
            }
        }

        child->parent = parent;
        child->op = op;

        if (child->matches_targets(match)) child->print();

        return true;
    }


    void cache_level(const int n, const bool numeric, std::unique_ptr<Node> &child) {
        // Largest depth that can still be reduced to one in the remaining characters
        for (int op_length = 1; op_length <= n; op_length++) {
            // Skip if there are no ops
            if (ops[op_length][numeric].empty() && (!numeric || ops[op_length - 1][true].empty())) continue;

            for (const auto &parent : cache[n - op_length]) {
                for (const Op &op : ops_for(*parent, op_length, numeric)) {
                    if (!extend_node(parent.get(), &op, child.get(), 0, max_depth(max_length - n))) continue;

                    // Already seen
                    child->cache_hash();
                    if (!seen.insert(child.get()).second) continue;

                    // Add the child to its cache level
                    cache[n].push_back(std::move(child));
                    child = std::make_unique<Node>();
                }
            }
        }
    }

    void search_dfs(const Node &parent, const int remaining, const int min_op_length) {
        Node child;
        for (int op_length = min_op_length; op_length < remaining; op_length++) {
            const int next_remaining = remaining - op_length;
            for (const bool numeric : {false, true}) {
                for (const Op &op : ops_for(parent, op_length, numeric)) {
                    if (!extend_node(&parent, &op, &child, 0, max_depth(next_remaining))) continue;

                    search_dfs(child, next_remaining, 1);
                }
            }
        }

        // At the length limit do more optimisations
        for (const Op *op : final_ops[remaining][parent.states[0].depth]) {
            match_after_op(parent, op);
        }
    }


    void cache_search() {
        using std::chrono::high_resolution_clock;

        // Reuse the candidate until it is accepted into the cache
        // to avoid having to allocate nodes that aren't used
        std::unique_ptr<Node> child = std::make_unique<Node>();
        for (int n = 1; n <= cache_length(); n++) {
            const auto start = high_resolution_clock::now();

            // Cache non-numeric endings first so they win equal length ties
            cache_level(n, false, child);
            cache_level(n, true, child);

            const std::chrono::duration<double, std::milli> duration = high_resolution_clock::now() - start;
            printf("Length %d: %zu expressions searched in %.03fms\n", n, cache[n].size(), duration.count());
        }
    }

    void dfs_search() {
        using std::chrono::high_resolution_clock;

        const auto start = high_resolution_clock::now();
        for (int n = cache_length(); n >= 0; n--) {
            // Start dfs with the op length that first crosses the cache cutoff
            const int min_op_length = cache_length() - n + 1;
            for (const auto &parent : cache[n]) {
                search_dfs(*parent, max_length - n, min_op_length);
            }
        }

        const std::chrono::duration<double, std::milli> duration = high_resolution_clock::now() - start;
        if (min_dfs() < max_length) {
            printf("Length %d-%d: searched in %.03fms\n", min_dfs(), max_length, duration.count());
        } else {
            printf("Length %d: search in %.03fms\n", max_length, duration.count());
        }
    }


    explicit Searcher(const int max_length, const int max_cache_length,
        const int64_t max_literal, const std::unordered_set<int64_t> &skip_literals,
        const std::vector<int64_t> &inputs, const std::vector<int64_t> &targets,
        const bool use_current, const std::vector<int64_t>& initial_stack,
        const std::vector<int64_t>& initial_x, const std::vector<int64_t>& initial_y,
        const bool custom_matcher,
        const std::function<bool(int64_t)> &transform, const std::function<bool(int64_t, int64_t)> &match,
        const int64_t min_value, const int64_t max_value,
        const bool final_boolean) :
        max_length(max_length), max_cache_length(max_cache_length),
        inputs(inputs), targets(targets),
        use_current(use_current), initial_stack(initial_stack),
        initial_x(initial_x), initial_y(initial_y),
        custom_matcher(custom_matcher), transform(transform), match(match),
        min_value(min_value), max_value(max_value),
        final_boolean(final_boolean)
    {
        // Always include "A"
        ops[1][false].push_back(Op::push("A", 10));
        total_ops++;

        // Conditionally include "_"
        if (use_current) {
            ops[1][false].push_back(Op("_", current, 1));
            total_ops++;
        }

        #define LENGTH op.name.length()

        // Build ops
        for (const Op& op : OPS) {
            if (LENGTH <= max_length) {
                ops[LENGTH][op.is_numeric].push_back(op);
                total_ops++;

                if (op.depth_change < max_depth_change) max_depth_change = op.depth_change;
            }
        }

        // Always include 0..9
        for (int64_t literal = 0; literal <= 9; literal++) {
            ops[1][true].push_back(Op::push(std::to_string(literal), literal, true));
            total_ops++;
        }

        // Build additional int literals
        for (int64_t literal = 11; literal <= max_literal; literal++) {
            if (skip_literals.contains(literal)) continue;

            const Op op = Op::push(std::to_string(literal), literal, true);
            ops[LENGTH][true].push_back(op);
            total_ops++;
        }

        // Build FINAL_OPS (for use in the last length)
        for (int length = 1; length <= max_length; length++) {
            for (const Op& op : ops[length][false]) {
                // Assumes that all positive depth_changes are constants or duplicates like "x" or "c"
                if (op.depth_change > 0 || op.image == Image::None) continue;

                // Don't consider ops which cannot reach the target
                if (!custom_matcher && (MIN_TARGET < op.image.min || MAX_TARGET > op.image.max)) continue;

                if (final_boolean && op.image != Image::Boolean) continue;

                if (const int starting_depth = 1 - op.depth_change; starting_depth <= max_length + 1) {
                    final_ops[length][starting_depth].push_back(&op);
                }
            }
        }

        // Initialise root
        Node* root = new Node();
        for (size_t i = 0; i < num_inputs(); i++) {
            auto& [stack, depth, _, x, y] = root->states[i];

            for (const int64_t val : initial_stack) {
                stack[depth] = val;
                depth++;
            }

            if (!inputs.empty()) {
                stack[depth] = inputs[i];
                depth++;

                if (use_current) _ = inputs[i];
            }

            if (!initial_x.empty()) {
                x = INITIAL_X[i];
            }
            if (!initial_y.empty()) {
                y = INITIAL_Y[i];
            }
        }

        // Initialise hashset
        root->cache_hash();
        seen.insert(root);

        // Initialise cache;
        cache.reserve(min_dfs());
        cache[0].reserve(1);
        cache[0].emplace_back(root);
    }

    void print_init() const {
        printf("Mapping on %ld inputs provided.\n", num_inputs());
        printf("Searching expressions up to length %d, caching up to length %d.\n", max_length, cache_length());
        putchar('\n');

        printf("%d ops enabled, including integer literals <= %d.\n", total_ops, MAX_LITERAL);
        putchar('\n');

        printf("Factorization enabled for values <= %ld.\n", MAX_FACTOR);
        printf("Intermediate values restricted to %ld <= x <= %ld.\n", min_value, max_value);
        putchar('\n');
        putchar('\n');
    }
};

#endif
