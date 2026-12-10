TESTS = {
    "primality": dict(
        MAX_LENGTH=2,
        MAX_CACHE_LENGTH=1,
        INPUTS=(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13),
        TARGETS=(0, 1, 1, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1),
        BEST_SOLUTION="|p",
    ),
    "binomial": dict(
        MAX_LENGTH=7,
        MAX_CACHE_LENGTH=5,
        INPUTS=(1, 2, 3, 4),
        TARGETS=(4495, 2332880, 177910271, 5076503124),
        BEST_SOLUTION="^5#v3|C",
    ),
    "simple-negatives": dict(
        MAX_LENGTH=7,
        MAX_CACHE_LENGTH=5,
        MAX_LITERAL=99,
        INPUTS=(1, 2, 3, 4, 5),
        TARGETS=(-12, -8, -5, -3, -2),
        BEST_SOLUTION="9-3#44/",
    ),
}
