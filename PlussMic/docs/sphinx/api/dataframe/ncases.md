<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6af5646f5d13 -->

# DataFrame::ncases

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
std::int64_t DataFrame::ncases() const
```

## What It Does

Returns the number of cases (rows) in the frame. This is the same count that appears
as the first number in a printed frame's `[N cs x M feat]` footer, and the length
every case-aligned `Shelf` argument (the `Axis::Case` side of [`add()`](add.md),
[`eq()`](eq.md), and similar methods) is checked against.

- `ncases()` counts rows, not distinct case labels — a frame is not required to have
  unique case labels, so `ncases()` can exceed the number of *distinct* labels
  reported by [`ndistinct()`](ndistinct.md) on the case axis.
- Every feature `Shelf` in the frame has exactly `ncases()` elements; this is an
  invariant the frame maintains internally.

## Parameters

`None`

## Returns

`std::int64_t`
    The number of cases in the frame.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Read the case count directly.

<!-- example: table/reference/dataframe/ncases_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out = scores.ncases();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 2

An empty slice of the frame still has its other dimension.

<!-- example: table/reference/dataframe/ncases_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  std::cout << frame << "\n";
  auto none = frame.slice(0, 0);
  std::cout << none.ncases() << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
2    | 9     5   
-----------------
[3 cs x 2 feat]
0
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/ncases_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  auto none = frame.slice(0, 0);
  DataFrame bad;
  try {
    std::cout << bad.ncases() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ncases: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ncases: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::nfeatures`](nfeatures.md): the companion count for columns instead of
  rows.
- [`DataFrame::shape`](shape.md): both counts together as one value.
- [`DataFrame::ndistinct`](ndistinct.md): count of distinct values, as opposed to raw
  row count.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mul.html">
    <span class="label">Previous</span>
    <span class="title">mul</span>
  </a>
  <a class="next-link" href="ndistinct.html">
    <span class="label">Next</span>
    <span class="title">ndistinct</span>
  </a>
</div>

