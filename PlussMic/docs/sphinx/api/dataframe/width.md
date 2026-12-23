<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5b1f486bcd74 -->

# DataFrame::width

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
std::int64_t DataFrame::width() const
```

## What It Does

A convenience alias for [`nfeatures()`](nfeatures.md): the number of features
(columns) in the frame. Paired with [`height()`](height.md), it reads naturally
when you think of a frame as a grid — `height()` down, `width()` across. There is
no independent computation here: `width()` returns exactly what `nfeatures()`
returns.

- `width() == nfeatures() == shape().second` always — pick whichever name reads
  better at the call site.
- [`DataFrame::length`](length.md) builds directly on this: `length() == width() *
  height()`, the total cell count.

## Parameters

`None`

## Returns

`std::int64_t`
    The number of features in the frame — identical to `nfeatures()`, and to
    `shape().second`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Read the column count via `width()`.

<!-- example: table/reference/dataframe/width_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out = scores.width();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

An empty slice of the frame still has its other dimension.

<!-- example: table/reference/dataframe/width_2.cpp -->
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
  std::cout << none.width() << "\n";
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
2
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/width_3.cpp -->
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
    std::cout << bad.width() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "width: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
width: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::height`](height.md): the companion alias for `ncases()`.
- [`DataFrame::nfeatures`](nfeatures.md): the underlying accessor `width()` delegates to.
- [`DataFrame::length`](length.md): the total cell count, `width() * height()`.
- [`DataFrame::shape`](shape.md): both counts together as one pair.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="where.html">
    <span class="label">Previous</span>
    <span class="title">where</span>
  </a>
  <a class="next-link" href="zoom.html">
    <span class="label">Next</span>
    <span class="title">zoom</span>
  </a>
</div>

