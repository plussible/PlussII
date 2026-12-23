<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7f0e0a23d2be -->

# Shelf::ptype

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
std::string Shelf::ptype() const
```

## What It Does

Returns the broad payload family as a display string: `"Series"`, `"Note"`,
`"Timeline"`, or `"TimeIndex"` — the same information [`kind()`](kind.md) returns as
a typed `ShelfKind`, formatted for printing. This is the 1D analog of
`DataFrame::ptypes()`, which reports the same family names per feature.

- `ptype()` is for dispatching or displaying by payload *family*. Use
  [`dtype()`](dtype.md) when you need the concrete storage detail within that
  family (e.g. which numeric scalar type a `Series` shelf holds).
- Calling `ptype()` on an undefined shelf throws `"Shelf: undefined handle"`.

## Parameters

`None`

## Returns

`std::string`
    One of `"Series"`, `"Note"`, `"Timeline"`, `"TimeIndex"`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`ptype()` across all four payload kinds.

<!-- example: table/reference/shelf/ptype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numeric = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto text = Shelf(pluss::make_note({"a", "b"}));
  auto dates = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));

  std::cout << numeric.ptype() << "\n";
  std::cout << text.ptype() << "\n";
  std::cout << dates.ptype();
  return 0;
}
```

Output

```text
Series
Note
Timeline
```
<!-- /example -->

### Example 2

The ptype of a text shelf.

<!-- example: table/reference/shelf/ptype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b"}));
  std::cout << t.ptype() << "\n";
  return 0;
}
```

Output

```text
Note
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/ptype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b"}));
  Shelf bad;
  try {
    std::cout << bad.ptype() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ptype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ptype: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::kind`](kind.md): the same information as a typed `ShelfKind`,
  for use in C++ comparisons and `switch` statements.
- [`Shelf::dtype`](dtype.md): the concrete dtype, one level more specific.
- [`DataFrame::ptypes`](../dataframe/ptypes.md): the same summary across every
  feature of an entire frame.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="prod.html">
    <span class="label">Previous</span>
    <span class="title">prod</span>
  </a>
  <a class="next-link" href="put.html">
    <span class="label">Next</span>
    <span class="title">put</span>
  </a>
</div>

