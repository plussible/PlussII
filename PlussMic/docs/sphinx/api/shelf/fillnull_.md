<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2d352be83ffc -->

# Shelf::fillnull_

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf& Shelf::fillnull_(double value)
Shelf& Shelf::fillnull_(std::string_view value)
Shelf& Shelf::fillnull_(const pluss::Timeline& value)
Shelf& Shelf::fillnull_(const pluss::Duration& value)
```

## What It Does

The mutating counterpart to [`fillnull()`](fillnull.md): fills `NULL` cells with
`value` and updates `*this` in place, returning a reference to it, instead of
returning a new `Shelf`. Copy-on-write applies — if this shelf's storage is shared
with another `Shelf` (from a copy via the copy constructor or `operator=`), the
mutation clones the storage first, so the other shelf is unaffected. See Example 2.

```{note} Only the double overload is genuinely in-place
The `double` overload mutates the underlying `Series` storage directly through the
copy-on-write path. The `std::string_view`, `Timeline`, and `Duration` overloads are
implemented as `*this = fillnull(value);` — they call the functional
[`fillnull()`](fillnull.md) and reassign the result to `*this`. The end result and
copy-on-write behavior are the same either way; only the internal mechanism differs.
```

- Copy-on-write: mutating a shelf that shares storage with another (from a copy)
  detaches it first, leaving the other shelf untouched. See Example 2.
- Only the `double` overload mutates storage directly; the others reassign `*this`
  via the functional [`fillnull()`](fillnull.md). See the note above.
- The `double` overload's error message includes the underscore:
  `"Shelf::fillnull_(double) is only valid for Series payload"` — a detail that
  differs from the functional form's own message for the same overload.

## Parameters

**value**

Same as [`fillnull()`](fillnull.md) — the replacement for `NULL` cells,
selecting the overload (and required payload kind) by its C++ type.

## Returns

`Shelf&`
    A reference to `*this`, after the fill.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Fill in place; the return value is a reference to the same object.

<!-- example: table/reference/shelf/fillnull__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  readings.fillnull_(0.0);
  std::cout << readings; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  20
2  0
ptype: Series
```
<!-- /example -->

### Example 2

Copy-on-write: mutating a copy leaves the original shelf untouched.

<!-- example: table/reference/shelf/fillnull__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto original = Shelf(pluss::make_series({1.0, 2.0}),
      pluss::make_series(std::vector<bool>{true, false}));
  auto copy = original;

  copy.fillnull_(99.0);
  std::cout << original << "\n";
  std::cout << copy; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
ptype: Series

0  99
1  2
ptype: Series
```
<!-- /example -->

### Example 3

Payload-kind mismatches throw, same as the functional form.

<!-- example: table/reference/shelf/fillnull__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    notes.fillnull_(0.0);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::fillnull_(double) is only valid for Series payload
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/fillnull__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  Shelf bad;
  try {
    bad.fillnull_(0.0);
  } catch (const pluss::Error& e) {
    std::cout << "fillnull_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull_: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::fillnull`](fillnull.md): the functional (non-mutating) form.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnull.html">
    <span class="label">Previous</span>
    <span class="title">fillnull</span>
  </a>
  <a class="next-link" href="fillposinf.html">
    <span class="label">Next</span>
    <span class="title">fillposinf</span>
  </a>
</div>

