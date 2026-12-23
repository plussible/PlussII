<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bddf7db5b10f -->

# Shelf::shuffle

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::shuffle(std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Returns a new shelf with every entry in a random order — the same entries as the
original, just permuted. Internally this builds the index range `[0, size())`,
seeds a `std::mt19937_64` from `random_state` (or from `std::random_device` if
`random_state` is omitted), calls `std::shuffle`, and takes the result — so it's
equivalent to [`sample(size(), random_state, false)`](sample.md) but reads more
directly at the call site when you just want "reorder everything," rather than
"draw a subset."

```{important} random_state reproduces results on a given build, not across toolchains
As with [`sample()`](sample.md), `shuffle()` uses `std::shuffle`, whose exact
output for a given seed is not fixed by the C++ standard — only its statistical
properties are. The same `random_state` reliably reproduces the same permutation
*within one build* (same compiler, same standard library), but different
toolchains may legitimately produce a different permutation for the same seed. The
example output below reflects one particular build.
```

- Equivalent to `sample(size(), random_state, false)`, but expresses intent more
  directly for "reorder everything" use.
- Same length and kind as the original; no entries are dropped or duplicated.
- See the important callout above regarding cross-build reproducibility of a given
  `random_state`.

## Parameters

**random_state** (`std::optional<std::uint64_t>`, default `std::nullopt`)

Seed for the random number generator. Omitted (`std::nullopt`) draws a fresh,
non-reproducible seed each call via `std::random_device`.

## Returns

`Shelf`
    A new shelf of the same length and kind, with entries reordered.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Shuffle with a fixed seed, reproducible on this build.

<!-- example: table/reference/shelf/shuffle_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out = scores.shuffle(42);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  40
2  50
3  30
4  20
ptype: Series
```
<!-- /example -->

### Example 2

Two calls with the same `random_state` produce the same permutation on a given build.

<!-- example: table/reference/shelf/shuffle_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto a = scores.shuffle(99);
  auto b = scores.shuffle(99);
  std::cout << (a.as_series().host<double>() == b.as_series().host<double>());
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

Omitting `random_state` draws a fresh seed each call — two calls are not guaranteed to (and in practice essentially never do) match.

<!-- example: table/reference/shelf/shuffle_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto c = scores.shuffle();
  auto d = scores.shuffle();
  // c and d are each some permutation of {10, 20, 30, 40, 50}, independently drawn
  std::cout << d << "\n";
  return 0;
}
```

Output

```text
0  40
1  30
2  50
3  10
4  20
ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/shuffle_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out = bad.shuffle(42);
  } catch (const pluss::Error& e) {
    std::cout << "shuffle: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shuffle: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::sample`](sample.md): draw a random subset (or the whole shelf,
  reordered) with more control over count/fraction and replacement.
- [`Shelf::arrange`](arrange.md): reorder deterministically by value,
  rather than randomly.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shift.html">
    <span class="label">Previous</span>
    <span class="title">shift</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>

