<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 732fbb8a27f0 -->

# DataFrame::matmul

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::matmul(const DataFrame& other) const
```

## What It Does

Treats both frames as plain numeric matrices — cases as rows, features as columns —
and computes the standard matrix product between them: `this` (shape `ncases() x
nfeatures()`) times `other` (shape `other.ncases() x other.nfeatures()`). This means
`other`'s **case count** must equal this frame's **feature count**, exactly like
ordinary matrix multiplication requires the left matrix's column count to match the
right matrix's row count.

- `other.ncases()` must equal `this->nfeatures()`; a mismatch throws
  `"DataFrame::matmul: left feature count must equal right case count"`.
- Neither operand may contain any missing values — `matmul()` throws
  `"DataFrame::matmul: null values are not supported"` if either frame has a `NULL`
  cell anywhere.
- Both operands must be entirely numeric; a `Note`, `Timeline`, or `TimeIndex` feature
  on either side is not a supported combination for matrix multiplication.
- The result's feature names always come from `other`, and its case labels always
  come from `this` — the same convention as ordinary matrix multiplication, where the
  result's row labels come from the left operand and its column labels come from the
  right.

## Parameters

**other** (`const DataFrame&`)

The right-hand matrix. Every feature on both frames must be numeric; `other.ncases()`
must equal `this->nfeatures()`.

## Returns

`DataFrame`
    A new frame of shape `(this->ncases(), other.nfeatures())`: `other`'s feature
    names, and this frame's case labels.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Multiply a 2x2 numeric frame by another 2x2 numeric frame.

<!-- example: table/reference/dataframe/matmul_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto a = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 3.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0}))},
  });
  std::cout << a; std::cout << "\n";
  auto b = DataFrame({
      {"p", Shelf(pluss::make_series({5.0, 6.0}))},
      {"q", Shelf(pluss::make_series({7.0, 8.0}))},
  });
  std::cout << b; std::cout << "\n";
  auto product = a.matmul(b);
  std::cout << product; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | x     y   
-----------------
0    | 1     2   
1    | 3     4   
-----------------
[2 cs x 2 feat]
=================
     | p     q   
-----------------
0    | 5     7   
1    | 6     8   
-----------------
[2 cs x 2 feat]
=================
     | p     q   
-----------------
0    | 17    23  
1    | 39    53  
-----------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

A frame multiplied by an identity frame is unchanged.

<!-- example: table/reference/dataframe/matmul_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 3.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0}))},
  });
  auto identity = DataFrame({
      {"p", Shelf(pluss::make_series({1.0, 0.0}))},
      {"q", Shelf(pluss::make_series({0.0, 1.0}))},
  });
  std::cout << a.matmul(identity) << "\n";
  return 0;
}
```

Output

```text
=================
     | p     q   
-----------------
0    | 1     2   
1    | 3     4   
-----------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/matmul_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 3.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0}))},
  });
  auto identity = DataFrame({
      {"p", Shelf(pluss::make_series({1.0, 0.0}))},
      {"q", Shelf(pluss::make_series({0.0, 1.0}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.matmul(identity) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "matmul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
matmul: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::matrix`](matrix.md): the lower-level accessor for the raw numeric
  matrix behind a frame, without the multiplication.
- [`DataFrame::mul`](mul.md): elementwise (not matrix) multiplication between two
  frames or a frame and a scalar.
- [`DataFrame::corr`](corr.md): another numeric-matrix-wide computation, for
  pairwise correlation instead of a matrix product.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="match.html">
    <span class="label">Previous</span>
    <span class="title">match</span>
  </a>
  <a class="next-link" href="matrix.html">
    <span class="label">Next</span>
    <span class="title">matrix</span>
  </a>
</div>

