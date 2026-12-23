<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d8adecc3f2cb -->

# DataFrame::cumsum

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::cumsum(bool skip_nulls = true) const
DataFrame DataFrame::cumsum(Axis axis, bool skip_nulls = true) const
```

## What It Does

Replaces every numeric feature with its running (cumulative) sum, case by case: the
value at case `i` becomes the sum of that feature's values from the first case through
case `i` — a running total, not a single reduced summary value.

The interesting behavior to understand up front is what happens at a null. `cumsum()`
does not simply skip the *cell* the way [`sum()`](sum.md) skips nulls when reducing to
one total; a running total has to decide what to do at every case *after* the null too,
and that decision is controlled entirely by `skip_nulls`.

- `cumsum()` **replaces** each numeric feature's values with the running total; it does
  not add a new column alongside the original. Copy the original feature first (for
  example with [`assign()`](assign.md)) if you need both the raw and cumulative values
  side by side.
- Non-numeric features pass through completely unchanged.
- For the running product, minimum, or maximum instead of a running sum, see
  [`cumprod()`](cumprod.md), [`cummin()`](cummin.md), and [`cummax()`](cummax.md) — all
  four share the same `skip_nulls` semantics described here.

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Direction to accumulate along. `Axis::Case` (the default) runs down each feature's cases
in order — the usual "running total over time/rows" reading. Passing `Axis::Feature`
accumulates across a row's features left to right instead.

**skip_nulls** (`bool`, default `true`)

Controls what happens to the running total once a null is encountered:

- `true` (the default): a null produces a null *only at that case*. The running total is
  preserved underneath it and accumulation resumes normally from the next observed value
  — the null is a gap in the output, not a break in the running sum.
- `false`: the first null poisons every case after it. Once a null is hit, that case and
  every subsequent case in the cumulative output become null too.

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature replaced by its
    running total. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default behavior: a null is a gap, not a break.

<!-- example: table/reference/dataframe/cumsum_1.cpp -->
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
  auto running = scores.cumsum();  // skip_nulls = true (default)
  std::cout << running; std::cout << "\n";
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
1    | Bola     30   
2    | Chen     NULL 
3    | Dede     35   
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

`skip_nulls = false`: the null poisons everything after it.

<!-- example: table/reference/dataframe/cumsum_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"score",   Shelf(pluss::make_series({10.0, 20.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  auto running_strict = scores.cumsum(false);
  std::cout << running_strict; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | student  score
---------------------
0    | Ada      10   
1    | Bola     30   
2    | Chen     NULL 
3    | Dede     NULL 
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/cumsum_3.cpp -->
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
    auto running_strict = bad.cumsum(false);
  } catch (const pluss::Error& e) {
    std::cout << "cumsum: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cumsum: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::sum`](sum.md): a single reduced total per feature, instead of a running
  total per case.
- [`DataFrame::cumprod`](cumprod.md), [`DataFrame::cummax`](cummax.md),
  [`DataFrame::cummin`](cummin.md): the other cumulative reductions.
- [`DataFrame::fillnull`](fillnull.md): resolve nulls before accumulating, if a gap
  should not appear in the running total at all.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cumprod.html">
    <span class="label">Previous</span>
    <span class="title">cumprod</span>
  </a>
  <a class="next-link" href="defined.html">
    <span class="label">Next</span>
    <span class="title">defined</span>
  </a>
</div>

