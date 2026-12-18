# Maybe ordering in C++17 and C++20 builds

These tests show that, with the `Maybe::operator<=>` added by
[#1761](https://github.com/nodejs/node-addon-api/pull/1761), the same generic
code gives different results when an addon is built as C++17 and when it is
built as C++20.

## How the test works

`Maybe` has no `<` in C++17, so a test that also compiles as C++17 has to check
for `<` before using it. `maybe_ordering.cc` does what generic code often does:
it uses `<` when a type has it and `==` otherwise.

- `AreEquivalent(a, b)` returns `!(a < b) && !(b < a)` when `<` exists, and
  `a == b` otherwise.
- `CountDistinct(values)` uses a `std::set` when `<` exists, and a linear search
  with `==` otherwise.

`test/binding.gyp` builds `maybe_ordering.cc` twice:

| Target | GCC, Clang | MSVC | Xcode |
|---|---|---|---|
| `binding_maybe_ordering_cpp17` | `-std=c++17` | `/std:c++17` | `c++17` |
| `binding_maybe_ordering_cpp20` | `-std=c++20` | `/std:c++20` | `c++20` |

`index.js` runs the same checks on both builds. It first checks that each build
reports the expected C++ version.

## Why the C++20 build fails

`Value` has no `<=>` of its own, but it converts implicitly to `napi_value`. In
C++20, `_value <=> other._value` in `Maybe::operator<=>` therefore compiles for
`Maybe<Value>` and for subclasses such as `Object` and `String`, and it compares
the two handles as pointers.

Each argument passed from JavaScript is a separate handle, even when the
JavaScript values are the same. So two `Maybe<Value>` holding `42` and `42` are
`==` (which uses `StrictEquals`), yet one is `<` the other.

In C++17, `Maybe` has no `<`, so the helpers use `==` and get the expected
results.

## Results

Same test source, Windows x64:

| Code | C++17 build | C++20 build |
|---|---|---|
| Without #1761 (its base commit `209151e`) | pass | pass |
| #1761 (`06b358a`) | pass | **fail** |
| #1761 with `Maybe::operator<=>` excluding `Value` types | pass | pass |
| #1761 with `operator<=>` deleted on `Value` | pass | pass |

Results of each check with #1761:

| Check | Expected | C++17 build | C++20 build |
|---|---|---|---|
| `Maybe<Value>` holding `42` and `42` are equivalent | `true` | `true` | **`false`** |
| `Maybe<Value>` holding `'abc'` and `'abc'` are equivalent | `true` | `true` | **`false`** |
| `Maybe<Object>` holding the same object are equivalent | `true` | `true` | **`false`** |
| `Maybe<String>` holding `'abc'` and `'abc'` are equivalent | `true` | `true` | **`false`** |
| `Maybe<Value>` holding `1` and `2` are equivalent | `false` | `false` | `false` |
| Distinct values among `1, 1, 'a', 'a', obj, obj` | `3` | `3` | **`6`** |

The test stops at the first failing check:

```
AssertionError [ERR_ASSERTION]: C++20: Maybe<Value> holding 42 and 42 should be equivalent
```

The two fixes in the last rows of the first table, both in `napi.h`:

```cpp
// In Maybe: no ordering when T is Value or a subclass.
  template <typename U = T>
    requires(!std::is_base_of_v<Value, U>)
  constexpr auto operator<=>(const Maybe<U>& other) const

// Or in Value: no ordering for Value at all in C++20.
#if defined(NAPI_HAS_CPP20_COMPARISONS)
  std::strong_ordering operator<=>(const Value& other) const = delete;
#endif
```

## Which builds are affected

node-gyp takes an addon's default C++ standard from the `common.gypi` of the
Node.js version it builds for:

| Node.js | Windows | Linux, macOS |
|---|---|---|
| 22 | C++20 | C++17 (`gnu++17`) |
| 24, 26 | C++20 | C++20 (`gnu++20`) |

So with #1761, whether `Maybe<Value>` is ordered depends on the Node.js version
and platform an addon is built for. The addon doesn't opt in.

## How to run

```
npm test --filter=maybe_ordering
```

This rebuilds the test addons first. On Windows with Node.js 26, use the same
settings as `.github/workflows/ci-win.yml`.

## Where this was checked

- Windows x64, Visual Studio 2026 (MSVC 14.52), node-gyp 13, Node.js 26: all
  rows above. The #1761 row ran `npm test --filter=maybe_ordering`. The other
  rows built only the two `binding_maybe_ordering_*` targets.
- Linux: the Makefiles that gyp generates with the Node.js 26 `common.gypi` were
  built with clang++ 21 and libstdc++ under `-Werror -Wall -Wextra -Wpedantic`.
  The compile lines end with `-std=gnu++20 -std=c++17` and
  `-std=gnu++20 -std=c++20`, so each target uses its own standard. The addons
  were not run on Linux.
- macOS was not checked.

MSVC prints `warning D9025: overriding '/std:c++20' with '/std:c++17'` for the
C++17 build. This is expected: Node.js passes `-std:c++20`, and the target's
`/std:c++17` comes after it.
