<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 86ae8f2fc8be -->

# Shelf::clip

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::clip(double min_value, double max_value) const
```

## What It Does

Clamps every element into the closed interval `[min_value, max_value]` — a value
below `min_value` becomes `min_value`, a value above `max_value` becomes
`max_value`, and everything in between is left untouched. Requires the shelf to be
`Series`-kind.

- Requires the calling shelf to be `Series`-kind.
- Both bounds are inclusive.
- A `NULL` cell on input stays `NULL` on output.

## Parameters

**min_value** (`double`)

The lower bound. Values below this are raised to it.

**max_value** (`double`)

The upper bound. Values above this are lowered to it.

## Returns

`Shelf`
    A new `Series`-kind shelf, same length as `*this`, with every value clamped
    into `[min_value, max_value]`.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Values outside the bounds are pulled to the nearest bound; values already inside are untouched.

<!-- example: table/reference/shelf/clip_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out = scores.clip(15.0, 35.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  15
1  20
2  30
3  35
ptype: Series
```
<!-- /example -->

### Example 2

A non-`Series` shelf throws.

<!-- example: table/reference/shelf/clip_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = notes.clip(0.0, 1.0);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::clip is only valid for Series payload
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/clip_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.clip(1.0,2.0);
    std::cout << "clip: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::clip is only valid for Series payload
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/clip_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    auto out = bad.clip(15.0, 35.0);
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clip: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::abs`](abs.md): a different sign/magnitude transform, not a range clamp.
- [`Shelf::between`](between.md): test membership in a range, rather than clamping into it.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="chars.html">
    <span class="label">Previous</span>
    <span class="title">chars</span>
  </a>
  <a class="next-link" href="compare.html">
    <span class="label">Next</span>
    <span class="title">compare</span>
  </a>
</div>

