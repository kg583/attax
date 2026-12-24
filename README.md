# attax

[Stax](https://staxlang.xyz/#) is a stack-oriented, hypercompressible golflang designed and maintained by Tom Theisen. [pysearch](https://github.com/lynn/pysearch) is a tool created by the code golf community for brute-forcing Python (or, generally, C-like) "magic formulas". This is our humble attempt to unite the two.

If you're not yet familiar with Stax, please play around with it in the online interpreter, and check out the docs and code.golf wiki for an introduction and tips.

## Usage

Prerequisites: a C++20 compiler (the default is `g++`), Make and Boost.

Edit the search parameters and `inputs`/`targets` in `params.h` and run with:

```bash
make run
```

You can benchmark and test with `python3 benchmarks/run.py`. And add tests in `benchmarks/tests.py`.

## Example

Let's find a formula for checking if a number is prime. Let's say we are given an integer **x**, where 1 <= **x** <= 13, so it only needs to work for integer inputs in those bounds.

If you are familiar with Stax, you would know there's primality test operator built-in:

```Stax
|p
```

Let's see if attax can find this solution. First we need to set the inputs and targets in params.h:

```cpp
static constexpr auto INPUTS = Array(
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13
);

static constexpr auto TARGETS = Array(
    0, 1, 1, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1
);
```

Attax will give you all possible solutions up to your target length, so to reduce clutter and running time you can optionally limit your **MAX_LENGTH**. Since we know `|p` is a solution and it has a character length of 2, we can set the **MAX_LENGTH** to be 2.

```cpp
#define MAX_LENGTH 2

// Cache prefixes up to this length before switching to dfs
#define MAX_CACHE_LENGTH 2
```

The **MAX_CACHE_LENGTH** can be the same or less than the **MAX_LENGTH**. The higher **MAX_CACHE_LENGTH** is, the better. However, if you run out of memory, try reducing the **MAX_CACHE_LENGTH**.

OK, let's run it with `make run`.
```txt
$ make run
Length 1 done (25 expressions)
|p
Length 2 done
```

Nice, it found it. Let's make it more interesting by disabling any prime-related operators. In `params.h` you can comment out any operators you don't want to search with.

```cpp
        // Op::unary("|6", nth_prime),
        ...
        // Op::unary("|p", is_prime),
        ...
        // Op::unary(":p", last_prime),
        // Op::unary(":P", next_prime),
        // Op::unary(":t", totient),
```

Running it again at **MAX_LENGTH** 6, it finds a whole host of weird magic formulae:

```txt
$ make run
Length 1 done (25 expressions)
Length 2 done (539 expressions)
Length 3 done (10817 expressions)
Length 4 done (147345 expressions)
Length 5 done (1206151 expressions)
c#6I!!
c#6IO<
c#6IOt
c#6IZ<
c#7IO<
c#6I0>
c#6I1>
c#6I1t
c#7I1>
c#7I2>
c#6I:+
Length 6 done
```

Tuning the enabled ops and **MAX_LITERAL** bound will enable further magic to be found, at the cost of runtime and memory for the expression cache.

## Search Procedure

We search over Stax snippets which send some input vector **u** of values to an output vector **v**, not caring for what the snippet does to values not in **u**; Stax has bigints, bigrats, and good ol' floats, but we restrict to the case of integer vectors for now.

### Expressions

Akin to pysearch, we generate all possible expressions of a given length, with result caching to prune formulas which are identical on the inputs, immediate failure on erroring, overflowing, or non-functional formulas, and some manual insight to prevent obvious redundancies. Expressions are also pruned if it is strictly impossible for the stack to collapse back down to a single value within the remaining bytes (ternary ops are disabled by default to improve this step).

Since Stax uses postfix notation, expressions are simply sequences of stack operations (implemented as chains of node structs), which might push a value (`12`), operate on the top few values (`+`), or rearrange the stack (`a`). We also have two registers at our disposal, `X` & `Y`, as well as the input stack, which can act as a sort of register stack if the situation permits (but we do not make use of it).

#### Int to Int Ops

| **Op** | **Code**        | **Status** |   | **Op** | **Code**                | **Status** |
|--------|-----------------|------------|---|--------|-------------------------|------------|
| `123` | `123`            | Done       |   | `\|%`  | `a b -> a // b a % b`   | Done       |
| `O`   | Tuck `1`         | Done       |   | `\|/`  | `a // b ** v_b(a)`      | Done       |
| `Z`   | Tuck `0`         | Done       |   | `\|<`  | `a << b`                | Done       |
|       |                  |            |   | `\|>`  | `a >> b`                | Done       |
| `a`   | `a b c -> c a b` | Done       |   | `\|1`  | `(-1) ** a`             | Done       |
| `b`   | `a b -> a b a b` | Done       |   | `\|2`  | `2 ** a`                | Done       |
| `c`   | `a b -> a a b`   | Done       |   | `\|5`  | `a`th Fibonacci number  | Done       |
| `d`   | `a b -> b`       | Done       |   | `\|6`  | `a`th prime             | Done       |
| `n`   | `a b -> b a b`   | Done       |   | `\|a`  | `abs(a)`                | Done       |
| `[`   | `a b -> a b b`   | Done       |   | `\|C`  | `a nCr b`               | Done       |
| `s`   | `a b -> b a`     | Done       |   | `\|e`  | `(a + 1) % 2`           | Done       |
|       |                  |            |   | `\|F`  | `a!`                    | Done       |
| `+`   | `a + b`          | Done       |   | `\|g`  | `gcd(a,b)`              | Done       |
| `-`   | `a - b`          | Done       |   | `\|l`  | `lcm(a,b)`              | Done       |
| `*`   | `a * b`          | Done       |   | `\|N`  | `int(a ** (1/b))`       | Done       |
| `/`   | `a // b`         | Done       |   | `\|p`  | Is `a` prime?           | Done       |
| `%`   | `a % b`          | Done       |   | `\|q`  | `int(sqrt(a))`          | Done       |
| `#`   | `a ** b`         | Done       |   |        |                         |            |
| `^`   | `a + 1`          | Done       |   | `:~`   | `a \| 2**bitlen(a) - 1` | Done       |
| `v`   | `a - 1`          | Done       |   | `:!`   | Does `gcd(a,b) == 1`?   | Done       |
| `h`   | `a // 2`         | Done       |   | `:-`   | `abs(a - b)`            | Done       |
| `H`   | `a * 2`          | Done       |   | `:@`   | `(a >> b) & 1`          | Done       |
| `I`   | `a & b`          | Done       |   | `:[`   | `a & ~(1 << b)`         | Done       |
| `M`   | `a \| b`         | Done       |   | `:]`   | `a \| (1 << b)`         | Done       |
| `S`   | `a ^ b`          | Done       |   | `::`   | `a ^ (1 << b)`          | Done       |
| `J`   | `a ** 2`         | Done       |   | `:/`   | `v_b(a)`                | Done       |
| `N`   | `-a`             | Done       |   | `:+`   | `sign(a)`               | Done       |
| `t`   | `min(a, b)`      | Done       |   | `:1`   | `bit_count(a)`          | Done       |
| `T`   | `max(a, b)`      | Done       |   | `:2`   | `int(log(a,2))`         | Done       |
|       |                  |            |   | `:A`   | `int(log(a,10))`        | Done       |
| `!`   | `!a`             | Done       |   | `:b`   | Is `b <= a < c`?        | Done       |
| `<`   | `a < b`          | Done       |   | `:c`   | `min(max(a, b), c)`     | Done       |
| `>`   | `a > b`          | Done       |   | `:C`   | `a`th Catalan number    | Done       |
| `=`   | `a == b`         | Done       |   | `:g`   | `a & -a`                | Done       |
|       |                  |            |   | `:G`   | `2**int(log(a,2))`      | Done       |
| `X`   | Set `X`          | Done       |   | `:J`   | `a b -> a**2 b**2`      | Done       |
| `Y`   | Set `Y`          | Done       |   | `:m`   | `ceil(a / b) * b`       | Done       |
| `x`   | Push `X`         | Done       |   | `:N`   | Does `a == k ** b`?     | Done       |
| `y`   | Push `Y`         | Done       |   | `:p`   | Largest prime `< a`     | Done       |
|       |                  |            |   | `:P`   | Next prime `>= a`       | Done       |
| `\|d` | Push stack depth | Done       |   | `:t`   | `totient(a)`            | Done       |

#### Int to Float Ops

#### Float to Int Ops

#### Other Ops

#### Constants

| **Constant** | **Value**     |
|--------------|---------------|
| `A`          | `10`          |
| `U`          | `-1`          |
| `VB`         | `2 ** 8`      |
| `Vk`         | `10 ** 3`     |
| `Vm`         | `0x7ffffffff` |
| `VM`         | `10 ** 6`     |
| `Vu`         | `2 ** 32`     |

### Cramming

In its quest for ultimate code shortness, Stax has [multiple forms of array compression](https://github.com/tomtheisen/stax/blob/master/docs/compressed.md) built in (which we'll call "cramming" from here on). Though they differ in their specific application, they all have the general form of converting the array into a compressed bit sequence, realizing this sequence as a number in base 92-94, then encoding the digits in printable ASCII.

The space of all possible crammed arrays is prohibitively large, so we cannot simply inject them into the expression-generating searcher. Instead, we note that crammed arrays are actually able to replace *any* magic formula: if `x` contains the cramming of **u** and `y` the cramming of **v**, then `xIy@` is a valid formula. Such a formula might be terribly long when applied to **u**, but the upshot is that we can perform this construction on the intermediate output of **u'** of *any* expression found by our normal search.

Thus, we consider possible "templates" which take an intermediate **u'** and attach some short final step involving a crammed array (perhaps with some restrictions on **u'**); these are guaranteed to yield a valid formula and just might be short too.

#### Templates

| **Template** | **Restriction(s)**                   | **Status** |
|--------------|--------------------------------------|------------|
| `xIy@`       | N/A                                  | TODO       |
| `x@`         | **u'** is distinct mod `x%`          | TODO       |
| `xIy+`       | **v** is (nearly) a contiguous range | TODO       |

### Other Considerations

Stax has a plethora of ad-hoc shortenings that we must manually add checks for (some of which are already done by tools in the online interpreter). To name just a few (none of which we have implemented yet):
- If **v** is periodic, array access with `@` can loop, or the period can be multiplied with `*`
- If **v** is a bit-array, it can be obtained via `:B`
- Some specific **v** (made of printable ASCII) are built-in constants
- Some useful ops require passing to arrays first (e.g. `E|+` for sum-of-digits) (regard these as "macro" ops?)

