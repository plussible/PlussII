<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1339aabd225b -->

# DataFrame::cummin

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::cummin(bool skip_nulls = true) const
DataFrame DataFrame::cummin(Axis axis, bool skip_nulls = true) const
```

## What It Does

Replaces every numeric feature with its running (cumulative) minimum, case by case:
the value at case `i` becomes the smallest value seen in that feature from the first
case through case `i`, not a single reduced summary value.

`cummin()`, [`cummax()`](cummax.md), [`cumprod()`](cumprod.md), and
[`cumsum()`](cumsum.md) are all thin wrappers over the same underlying running-statistic
machinery, so they all share identical `axis` and `skip_nulls` semantics — only the
running operation itself (min, max, product, or sum) differs.

- `cummin()` **replaces** each numeric feature's values with the running minimum; it
  does not add a new column alongside the original.
- Non-numeric features pass through completely unchanged.
- For the running sum, product, or maximum instead, see [`cumsum()`](cumsum.md),
  [`cumprod()`](cumprod.md), and [`cummax()`](cummax.md) — all four share the
  `skip_nulls` semantics described here.
- To find *which case* holds each feature's minimum instead of a running value, see
  [`csmin()`](csmin.md).

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Direction to accumulate along. `Axis::Case` (the default) runs down each feature's
cases in order. Passing `Axis::Feature` accumulates across a row's features left to
right instead.

**skip_nulls** (`bool`, default `true`)

Controls what happens to the running minimum once a null is encountered:

- `true` (the default): a null produces a null *only at that case*. The running
  minimum is preserved underneath it and accumulation resumes normally from the next
  observed value.
- `false`: the first null poisons every case after it. Once a null is hit, that case
  and every subsequent case in the cumulative output become null too.

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature replaced by its
    running minimum. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default behavior: a null is a gap, not a break.

<!-- example: table/reference/dataframe/cummin_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"score",   Shelf(pluss::make_series({10.0, 20.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });

  std::cout << scores; std::cout << "\n";
  auto running_min = scores.cummin();  // skip_nulls = true (default)
  std::cout << running_min; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | student  score
---------------------
0    | Ada      10   
1    | Bola     20   
2    | Chen     NULL 
3    | Dede     5    
---------------------
[4 cs x 2 feat]
=====================
     | student  score
---------------------
0    | Ada      10   
1    | Bola     10   
2    | Chen     NULL 
3    | Dede     5    
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

`skip_nulls = false`: the null poisons everything after it.

<!-- example: table/reference/dataframe/cummin_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"score",   Shelf(pluss::make_series({10.0, 20.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  auto running_min_strict = scores.cummin(false);
  std::cout << running_min_strict; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | student  score
---------------------
0    | Ada      10   
1    | Bola     10   
2    | Chen     NULL 
3    | Dede     NULL 
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/cummin_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"score",   Shelf(pluss::make_series({10.0, 20.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  DataFrame bad;
  try {
    auto running_min_strict = bad.cummin(false);
  } catch (const pluss::Error& e) {
    std::cout << "cummin: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cummin: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::min`](min.md): a single reduced minimum per feature, instead of a
  running value per case.
- [`DataFrame::cummax`](cummax.md), [`DataFrame::cumprod`](cumprod.md),
  [`DataFrame::cumsum`](cumsum.md): the other cumulative reductions.
- [`DataFrame::csmin`](csmin.md): the case label where each feature's minimum occurs.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cummax.html">
    <span class="label">Previous</span>
    <span class="title">cummax</span>
  </a>
  <a class="next-link" href="cumprod.html">
    <span class="label">Next</span>
    <span class="title">cumprod</span>
  </a>
</div>

