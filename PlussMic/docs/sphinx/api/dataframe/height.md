<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9857b32db98d -->

# DataFrame::height

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
std::int64_t DataFrame::height() const
```

## What It Does

A convenience alias for [`ncases()`](ncases.md): the number of cases (rows) in the
frame. `height()` and `width()` exist as a pair, reading naturally when you think of
a frame as a grid — `height()` down, [`width()`](width.md) across — the same
convention many dataframe tools use, as an alternative to the `ncases()`/
`nfeatures()` naming for people coming from that background. There is no independent
computation here: `height()` returns exactly what `ncases()` returns.

- `height() == ncases() == shape().first` always — pick whichever name reads better
  at the call site.
- Like `ncases()`, `height()` counts rows, not distinct case labels.

## Parameters

`None`

## Returns

`std::int64_t`
    The number of cases in the frame — identical to `ncases()`, and to `shape().first`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Read the row count via `height()`.

<!-- example: table/reference/dataframe/height_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out = scores.height();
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

<!-- example: table/reference/dataframe/height_2.cpp -->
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
  std::cout << none.height() << "\n";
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

<!-- example: table/reference/dataframe/height_3.cpp -->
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
    std::cout << bad.height() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "height: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
height: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::width`](width.md): the companion alias for `nfeatures()`.
- [`DataFrame::ncases`](ncases.md): the underlying accessor `height()` delegates to.
- [`DataFrame::shape`](shape.md): both counts together as one pair.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="head.html">
    <span class="label">Previous</span>
    <span class="title">head</span>
  </a>
  <a class="next-link" href="info.html">
    <span class="label">Next</span>
    <span class="title">info</span>
  </a>
</div>

