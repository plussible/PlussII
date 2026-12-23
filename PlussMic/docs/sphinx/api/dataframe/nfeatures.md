<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d37344265293 -->

# DataFrame::nfeatures

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
std::int64_t DataFrame::nfeatures() const
```

## What It Does

Returns the number of features (columns) in the frame. This is the second number in a
printed frame's `[N cs x M feat]` footer, and the length every feature-aligned
`Shelf` argument (the `Axis::Feature` side of [`add()`](add.md), [`eq()`](eq.md), and
similar methods) is checked against.

- `nfeatures()` always equals `features().size()` — the two are kept in sync by
  construction.
- Every case (row) in the frame has exactly `nfeatures()` cells; this is an invariant
  the frame maintains internally.

## Parameters

`None`

## Returns

`std::int64_t`
    The number of features in the frame.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Read the feature count directly.

<!-- example: table/reference/dataframe/nfeatures_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out = scores.nfeatures();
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

<!-- example: table/reference/dataframe/nfeatures_2.cpp -->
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
  std::cout << none.nfeatures() << "\n";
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

<!-- example: table/reference/dataframe/nfeatures_3.cpp -->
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
    std::cout << bad.nfeatures() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nfeatures: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nfeatures: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::ncases`](ncases.md): the companion count for rows instead of columns.
- [`DataFrame::shape`](shape.md): both counts together as one value.
- [`DataFrame::features`](features.md): the actual ordered name list this count
  matches the length of.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ne.html">
    <span class="label">Previous</span>
    <span class="title">ne</span>
  </a>
  <a class="next-link" href="notinf.html">
    <span class="label">Next</span>
    <span class="title">notinf</span>
  </a>
</div>

