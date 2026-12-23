<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b4b83a3b3bd3 -->

# DataFrame::shuffle

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::shuffle(std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Randomly permutes row (case) order, leaving the feature order and every value
untouched. It is exactly [`reshuffle(Axis::Case, random_state)`](reshuffle.md) under
a more discoverable name — reach for `shuffle()` whenever "randomly reorder the
rows" is literally what you mean, which covers the large majority of cases
(breaking up incidental ordering before sampling, building a randomized train/test
split, and so on); reach for [`reshuffle()`](reshuffle.md) directly only when you
specifically need to permute the *feature* axis instead.

- `shuffle()` never changes the feature order or any cell's value — only row
  position moves.
- Omitting `random_state` draws a fresh seed from `std::random_device` each call, so
  two unseeded calls essentially never produce the same order.
- `shuffle(random_state)` is identical to `reshuffle(Axis::Case, random_state)`;
  pick whichever name reads better at the call site.

## Parameters

**random_state** (`std::optional<std::uint64_t>`, default `std::nullopt`)

A seed for reproducible shuffling. Omit it (the default) for a non-deterministic
shuffle seeded from `std::random_device`. See [`reshuffle()`](reshuffle.md)'s Notes
for why a given seed's exact resulting permutation is not portable across builds.

## Returns

`DataFrame`
    A new frame with the same feature set and the same per-row values, in a
    permuted row order.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Shuffle row order, then verify the same rows are still all present.

<!-- example: table/reference/dataframe/shuffle_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << orders; std::cout << "\n";
  auto shuffled = orders.shuffle(42);
  std::cout << shuffled.ncases() << "\n";
  std::cout << shuffled.arrange({"id"}).equals(orders) << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 1     100    Accra 
1    | 2     120    Tema  
2    | 3     90     Kumasi
--------------------------
[3 cs x 3 feat]
3
1
```
<!-- /example -->

### Example 2

The same `random_state` reproduces the same permutation within one build.

<!-- example: table/reference/dataframe/shuffle_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto first = orders.shuffle(7);
  auto second = orders.shuffle(7);
  std::cout << first.equals(second) << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/shuffle_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto first = bad.shuffle(7);
  } catch (const pluss::Error& e) {
    std::cout << "shuffle: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shuffle: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::reshuffle`](reshuffle.md): the general form, supporting the feature
  axis as well.
- [`DataFrame::sample`](sample.md): draw a random subset of rows rather than
  permuting the full set.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shownull.html">
    <span class="label">Previous</span>
    <span class="title">shownull</span>
  </a>
  <a class="next-link" href="skew.html">
    <span class="label">Next</span>
    <span class="title">skew</span>
  </a>
</div>

