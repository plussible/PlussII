<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1452420d0fec -->

# Shelf::dtype

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
std::string Shelf::dtype() const
```

## What It Does

Returns the concrete dtype name of the underlying payload — one level more specific
than [`ptype()`](ptype.md)'s broad family name. For a `Series`-kind shelf this is
the scalar type's own name (`"float64"`, `"bool"`, `"int64"`, and so on); for `Note`
it's `"utf8"` (or `"bytes"`, for byte-string payloads); for `Timeline`/`TimeIndex`
it's `"datetime64[ns, <tz>]"`, including the timezone.

- `Series`-kind shelves report their scalar type by name (`"float64"`, `"bool"`,
  `"int64"`, etc.) — the same names `DataFrame::dtypes()` reports per feature.
- `Note`-kind shelves report `"utf8"` (or `"bytes"` for a byte-string payload).
- `Timeline`/`TimeIndex`-kind shelves report `"datetime64[ns, <tz>]"`, including the
  timezone.
- Calling `dtype()` on an undefined shelf throws `"Shelf: undefined handle"`.

## Parameters

`None`

## Returns

`std::string`
    The concrete dtype name, formatted per payload kind as described above.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`dtype()` across the payload kinds — note how it differs from [`ptype()`](ptype.md), which would report `"Series"` / `"Note"` / `"Timeline"` for the same shelves.

<!-- example: table/reference/shelf/dtype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numeric = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto text = Shelf(pluss::make_note({"a", "b"}));
  auto dates = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));

  std::cout << numeric.dtype() << "\n";
  std::cout << text.dtype() << "\n";
  std::cout << dates.dtype();
  return 0;
}
```

Output

```text
float64
utf8
datetime64[ns, UTC]
```
<!-- /example -->

### Example 2

The dtype of a text shelf.

<!-- example: table/reference/shelf/dtype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b"}));
  std::cout << t.dtype() << "\n";
  return 0;
}
```

Output

```text
utf8
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/dtype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b"}));
  Shelf bad;
  try {
    std::cout << bad.dtype() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dtype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dtype: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ptype`](ptype.md): the broader payload family, without concrete storage
  detail.
- [`DataFrame::dtypes`](../dataframe/dtypes.md): the same concrete-dtype summary
  across every feature of an entire frame.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropposinf.html">
    <span class="label">Previous</span>
    <span class="title">dropposinf</span>
  </a>
  <a class="next-link" href="duplicated.html">
    <span class="label">Next</span>
    <span class="title">duplicated</span>
  </a>
</div>

