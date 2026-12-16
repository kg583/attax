#ifndef STATE_H
#define STATE_H

#include <string.h>
#include <functional>
#include <memory>
#include "params.h"


class State {

public:
    int64_t stack[MAX_STACK];
    uint8_t depth = 0;

    int64_t _ = 10;
    int64_t x = 10;
    int64_t y = 10;

    bool operator==(const State &other) const noexcept {
        return depth == other.depth &&
        x == other.x && y == other.y &&
        memcmp(stack, other.stack, depth * sizeof stack[0]) == 0;
    }

    [[nodiscard]]
    int64_t top() const {
        return stack[depth - 1];
    }

    [[nodiscard]]
    bool matches_target(const int64_t target) const noexcept {
        return depth == 1 && MATCHER.match(top(), target);
    }
};


class Node {

public:
    std::array<State, NUM_INPUTS> states;
    const Node *parent = nullptr;
    const Op *op = nullptr;

    [[nodiscard]]
    bool matches_targets() const noexcept {
        for (size_t k = 0; k < NUM_INPUTS; k++) {
            if (!states[k].matches_target(TARGETS[k])) {
                return false;
            }
        }

        return true;
    }

    void cache_hash() noexcept {
        hash = 0;

        for (size_t i = 0; i < NUM_INPUTS; i++) {
            constexpr std::hash<int64_t> hash_value{};
            const auto & [stack, depth, _, x, y] = states[i];

            hash = 31 * hash + hash_value(depth);
            for (size_t j = 0; j < depth; j++) {
                hash = 31 * hash + hash_value(stack[j]);
            }
            hash = 31 * hash + hash_value(_);
            hash = 31 * hash + hash_value(x);
            hash = 31 * hash + hash_value(y);
        }
    }

    struct Hash {
        size_t operator()(const Node *node) const noexcept {
            return node->hash;
        }
    };

    struct Equal {
        bool operator()(const Node *left, const Node *right) const noexcept {
            return left->states == right->states;
        }
    };

private:
    size_t hash = 0;
};


typedef std::array<std::vector<std::unique_ptr<Node>>, CACHE_LENGTH + 1> Cache;


#endif
