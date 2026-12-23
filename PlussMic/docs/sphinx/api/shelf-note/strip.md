<!-- pluss-hand-authored -->

# ShelfNoteAccessor::strip

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
Shelf ShelfNoteAccessor::strip() const
Shelf ShelfNoteAccessor::strip(std::string_view chars) const
```

## What It Does

Trims characters from both ends of the bound shelf's cells — a direct forward
to [`Shelf::strip()`](../shelf/strip.md). Requires the bound shelf to be
`Note`-kind. Two distinct trimming policies:

- **No-argument overload**: trims the classic ASCII whitespace set (space, tab,
  newline, carriage return, form feed, vertical tab) from both ends.
- **`chars` overload**: trims by **character-set membership**, not by matching
  `chars` as a literal prefix/suffix substring — every leading/trailing
  character that appears anywhere in `chars` is removed, one at a time, until a
  character not in the set is reached.

- `ShelfNoteAccessor::strip()` is a one-line forward to
  [`Shelf::strip()`](../shelf/strip.md) — identical behavior and throws.
- The `chars` overload's set-membership semantics apply to
  [`lstrip()`](lstrip.md) and [`rstrip()`](rstrip.md) identically — one-sided
  versions of everything shown here.
- A null cell on input stays null on output.

## Parameters

**chars** (`std::string_view`, `chars`-overload only)

The set of characters to strip from each cell's edges. Order doesn't matter.

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as the bound shelf, with each cell's
    text trimmed.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The default overload trims ASCII whitespace from both ends.

<!-- example: table/reference/shelf_note/strip_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto skus = Shelf(pluss::make_note({"  SKU-1001\n", "\tSKU-1002", "SKU-1003   "}));
  auto out = skus.nt().strip();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  SKU-1001
1  SKU-1002
2  SKU-1003
ptype: Note
```
<!-- /example -->

### Example 2

The `chars` overload strips by character-set membership, not by matching a literal substring.

<!-- example: table/reference/shelf_note/strip_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = Shelf(pluss::make_note({"[[[SKU-1001]]]", "((SKU-1002))", "SKU-1003"}));
  auto out2 = codes.nt().strip("[]()");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  SKU-1001
1  SKU-1002
2  SKU-1003
ptype: Note
```
<!-- /example -->

### Example 3

A non-`Note` shelf throws — the same message [`Shelf::strip()`](../shelf/strip.md) produces directly.

<!-- example: table/reference/shelf_note/strip_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.nt().strip();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::strip is only valid for Note payload
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/strip_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto skus = Shelf(pluss::make_note({"  SKU-1001\n", "\tSKU-1002", "SKU-1003   "}));
  Shelf bad;
  try {
    auto out = bad.nt().strip();
  } catch (const pluss::Error& e) {
    std::cout << "strip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
strip: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::strip`](../shelf/strip.md): the direct, non-accessor form this
  method forwards to.
- [`ShelfNoteAccessor::lstrip`](lstrip.md) /
  [`ShelfNoteAccessor::rstrip`](rstrip.md): the one-sided equivalents.
- [`ShelfNoteAccessor::pad`](pad.md): the inverse operation — add characters
  instead of removing them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="starts.html">
    <span class="label">Previous</span>
    <span class="title">starts</span>
  </a>
  <a class="next-link" href="titlecase.html">
    <span class="label">Next</span>
    <span class="title">titlecase</span>
  </a>
</div>

