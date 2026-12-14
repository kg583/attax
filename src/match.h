#ifndef MATCH_H
#define MATCH_H


class Matcher {
public:
    const bool monotonic = true;

    [[nodiscard]]
    bool match(const int64_t actual, const int64_t target) const {
        return actual == target;
    }
};

class Default : public Matcher {};

class Truthy : public Matcher {
public:
    const bool monotonic = false;

    [[nodiscard]]
    bool match(const int64_t actual, const int64_t target) const {
        return (actual != 0) == (target != 0);
    }
};

class Mod : public Matcher {
public:
    const bool monotonic = false;
    const int64_t n;

    constexpr explicit Mod(const int64_t n) : n(n) {}

    [[nodiscard]]
    bool match(const int64_t actual, const int64_t target) const {
        return actual % n == target % n;
    }
};

class Custom : public Matcher {
public:
    const bool monotonic = false;

    [[nodiscard]]
    bool match(int64_t actual, int64_t target) const;
};

#endif
