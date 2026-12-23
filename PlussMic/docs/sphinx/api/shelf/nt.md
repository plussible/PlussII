<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4eb67b49b32b -->

# Shelf::nt

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfNoteAccessor Shelf::nt() const
```

## What It Does

Enters the dedicated text-operations accessor for this shelf — string stripping,
casing, length, pattern matching, splitting, padding, encoding, and more, one method
per operation. `nt()` requires the shelf to already be `Note`-kind.

Unlike [`tl()`](tl.md), which checks its payload kind **eagerly** (the moment you call
`.tl()`), `nt()` performs **no validation at all** when constructing the accessor —
it just binds a copy of the shelf. The `Note`-kind requirement is only enforced
**lazily**, the first time you call one of the accessor's own methods (`strip()`,
`lower()`, `has()`, and so on each independently check the payload kind before doing
any work). This means `shelf.nt()` alone never throws, even on a non-`Note` shelf —
the throw only happens once you actually call a method on the accessor. See Example 2.

Unlike [`DataFrame::nt()`](../dataframe/nt.md), which operates across every selected
feature at once, this accessor is bound to a single shelf — there's no equivalent of
`.features(...)` narrowing to do first.

This page previews the accessor's most common entry points. Every one of its methods
has its own dedicated, example-rich reference page — start at the
[ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference) and use
its left sidebar to jump straight to any method (`strip`, `has`, `count`, `split`,
`pad`, `replace`, and more).

- `nt()` performs no eager validation, unlike [`tl()`](tl.md) — a non-`Note` shelf
  only fails once you call a method on the accessor, not at `.nt()` itself.
- Every accessor method independently enforces the `Note`-kind requirement with its
  own error message (for example `"Shelf::lower: expected Note payload"`).
- No `options`/narrowing step is needed before calling `.nt()`, unlike
  [`DataFrame::nt()`](../dataframe/nt.md) — a `Shelf` is already a single payload.

## Parameters

`None`

## Returns

`ShelfNoteAccessor`
    A lightweight accessor bound to this shelf (its `Note`-kind isn't checked yet).
    Nearly every method on it returns a new `Shelf` with the text operation applied;
    the source shelf is never mutated.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Lowercase a `Note` shelf, then check whether it starts with a prefix.

<!-- example: table/reference/shelf/nt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}));

  auto lowered = cities.nt().lower();
  std::cout << lowered; std::cout << "\n";
  auto starts_a = cities.nt().starts("A");
  std::cout << starts_a; std::cout << "\n";
  return 0;
}
```

Output

```text
0  accra
1  tema
2  kumasi
ptype: Note

0  true
1  false
2  false
ptype: Series
```
<!-- /example -->

### Example 2

`nt()` itself never throws — the `Note`-kind check happens lazily, on the accessor's first method call.

<!-- example: table/reference/shelf/nt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0}));
  auto accessor = numbers.nt();  // does not throw

  try {
    auto bad = accessor.lower();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::lower: expected Note payload
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/nt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}));
  Shelf bad;
  try {
    auto lowered = bad.nt().lower();
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nt: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::tl`](tl.md): the equivalent dedicated accessor for `Timeline`/`TimeIndex`
  payloads, which validates its payload kind eagerly instead of lazily.
- [`Shelf::label`](label.md): the dedicated accessor for the case-label axis, which
  works regardless of the shelf's own payload kind.
- [`DataFrame::nt`](../dataframe/nt.md): the frame-level equivalent, which requires
  every selected feature to already be `Note`-kind and validates eagerly.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nposinf.html">
    <span class="label">Previous</span>
    <span class="title">nposinf</span>
  </a>
  <a class="next-link" href="pad.html">
    <span class="label">Next</span>
    <span class="title">pad</span>
  </a>
</div>

