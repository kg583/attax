#ifndef MATCH_H
#define MATCH_H


class Matcher {
public:
    const bool monotonic = true;

    [[nodiscard]]
    virtual constexpr int64_t transform(const int64_t val) const {
        return val;
    }

    [[nodiscard]]
    constexpr bool match(const int64_t actual, const int64_t target) const {
        return transform(actual) == transform(target);
    }
};

class Default : public Matcher {};

class Truthy : public Matcher {
public:
    const bool monotonic = false;

    [[nodiscard]]
    constexpr int64_t transform(const int64_t val) const {
        return val != 0;
    }
};

class Mod : public Matcher {
public:
    const bool monotonic = false;
    const int64_t n;

    constexpr explicit Mod(const int64_t n) : n(n) {}

    [[nodiscard]]
    constexpr int64_t transform(const int64_t val) const {
        const int64_t r = val % n;
        return r < 0 ? r + n : r;
    }
};

class Custom : public Matcher {
public:
    const bool monotonic = false;

    [[nodiscard]]
    constexpr int64_t transform(int64_t val) const;

    [[nodiscard]]
    constexpr bool match(int64_t actual, int64_t target) const;
};

#endif
