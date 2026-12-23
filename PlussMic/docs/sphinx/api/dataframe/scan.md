<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2573bc7ad7c9 -->

# DataFrame::scan

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::scan(ScanStatistic statistic, bool skip_nulls = true) const
DataFrame DataFrame::scan(ScanStatistic statistic, Axis axis, bool skip_nulls = true) const
```

## What It Does

The general-purpose running/cumulative-statistic engine behind
[`cumsum()`](cumsum.md), [`cumprod()`](cumprod.md), [`cummin()`](cummin.md), and
[`cummax()`](cummax.md) — each of those four is exactly `scan()` with one fixed
`ScanStatistic`:

- `cumsum(...)` = `scan(ScanStatistic::Sum, ...)`
- `cumprod(...)` = `scan(ScanStatistic::Product, ...)`
- `cummin(...)` = `scan(ScanStatistic::Minimum, ...)`
- `cummax(...)` = `scan(ScanStatistic::Maximum, ...)`

Call `scan()` directly when you want to select the statistic dynamically (as a
variable rather than a fixed call name); reach for the four named convenience
methods otherwise, since they read more clearly at the call site.

- `scan()` **replaces** each numeric feature's values with the running statistic; it
  does not add a new column alongside the original.
- Non-numeric features pass through completely unchanged.
- `ScanStatistic::Sum`/`Product`/`Minimum`/`Maximum` are the only four supported
  statistics; there is no running mean or running standard deviation available
  through `scan()`.

## Parameters

**statistic** (`ScanStatistic`)

Which running statistic to compute down (or across) each numeric feature:
`ScanStatistic::Sum`, `Product`, `Minimum`, or `Maximum`.

**axis** (`Axis`, default `Axis::Case`)

Direction to accumulate along. `Axis::Case` (the default) runs down each feature's
cases; `Axis::Feature` accumulates across a row's features left to right instead.

**skip_nulls** (`bool`, default `true`)

Controls what happens once a null is encountered — identical semantics to
[`cumsum()`](cumsum.md)'s `skip_nulls`:

- `true` (the default): a null produces a null only at that case; the running
  statistic is preserved underneath it and resumes normally at the next observed
  value.
- `false`: the first null poisons every case after it, all the way to the end of
  that feature.

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature replaced by
    its running `statistic`. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compute a running maximum — a null is a gap, not a break (the default).

<!-- example: table/reference/dataframe/scan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Bola", "Chen", "Dede"}))},
      {"score",   Shelf(pluss::make_series({10.0, 20.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  std::cout << scores; std::cout << "\n";
  auto running_max = scores.scan(ScanStatistic::Maximum);  // skip_nulls = true (default)
  std::cout << running_max; std::cout << "\n";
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
1    | Bola     20   
2    | Chen     NULL 
3    | Dede     20   
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

`skip_nulls = false`: the null poisons everything after it.

<!-- example: table/reference/dataframe/scan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Bola", "Chen", "Dede"}))},
      {"score",   Shelf(pluss::make_series({10.0, 20.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  auto strict = scores.scan(ScanStatistic::Maximum, false);
  std::cout << strict; std::cout << "\n";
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
3    | Dede     NULL 
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/scan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Bola", "Chen", "Dede"}))},
      {"score",   Shelf(pluss::make_series({10.0, 20.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  DataFrame bad;
  try {
    auto strict = bad.scan(ScanStatistic::Maximum, false);
  } catch (const pluss::Error& e) {
    std::cout << "scan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scan: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::cumsum`](cumsum.md), [`DataFrame::cumprod`](cumprod.md),
  [`DataFrame::cummin`](cummin.md), [`DataFrame::cummax`](cummax.md): the four named
  convenience wrappers around this method, one per `ScanStatistic`.
- [`DataFrame::sum`](sum.md), [`DataFrame::max`](max.md): the single reduced totals,
  instead of a running value per case.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="save_txt.html">
    <span class="label">Previous</span>
    <span class="title">save_txt</span>
  </a>
  <a class="next-link" href="scribbelize.html">
    <span class="label">Next</span>
    <span class="title">scribbelize</span>
  </a>
</div>

