<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 201612c9cbfa -->

# Shelf::label

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfLabelAccessor Shelf::label() const
```

## What It Does

Enters the dedicated accessor for this shelf's **case-label axis** — the per-row
index every shelf carries, independently of its own payload kind. `label()` itself
does nothing but bind the accessor to the current shelf; the accessor exposes
inspection (`.values()`, `.has()`), promoting an explicit label shelf and clearing it
back to the default (`.set()`, `.range()`, `.reset()`), alignment (`.align()`),
Index-style set operations between two label shelves (`.unite()`, `.intersect()`,
`.diff()`, `.symdiff()`), positional lookup (`.find()`, `.pos()`, `.slice()`), and
missing-label handling (`.fillnull()`, `.isnull()`, `.notnull()`).

`Shelf::label()` is the 1D foundation this machinery is built on — a `DataFrame`'s
own case-label axis is itself a `Shelf`, and [`DataFrame::labels()`](../dataframe/labels.md)
adds frame-specific concerns (multi-level names, ordering, renaming, dropping,
`codes()`/`levels()`) on top of this same 1D surface.

This page previews the accessor's most common entry points. Every one of its methods
has its own dedicated, example-rich reference page — start at the
[ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference) and use
its left sidebar to jump straight to any method (`values`, `set`, `reset`, `unite`,
`find`, `pos`, and more).

- `.values()` returns the explicit label shelf if one is set, otherwise the default
  `0..n-1` range labels — matching the Pluss hybrid alignment model.
- `.has()` reports whether **explicit** labels are set (`false` for the default range
  labels), not merely whether the shelf itself is defined.
- `.set()`, `.range()`, `.reset()`, `.align()`, and `.fillnull()` are non-mutating —
  each returns a new `Shelf`.
- `DataFrame::labels().values()` returns the frame's case-label shelf as a whole;
  `Shelf::label()` is where 1D relabeling and 1D label alignment actually live —
  the frame-level accessor delegates to this one under the hood.

## Parameters

`None`

## Returns

`ShelfLabelAccessor`
    A lightweight accessor bound to this shelf. Methods that inspect labels return a
    `Shelf` or `bool`; methods that transform the label axis return a new `Shelf`.
    The source shelf is never mutated.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A shelf with no explicit labels reports default `0..n-1` range labels, and `.has()` correctly reports there's nothing explicit set.

<!-- example: table/reference/shelf/label_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto labels = scores.label().values();
  std::cout << labels; std::cout << "\n";

  auto has_explicit = scores.label().has();
  std::cout << has_explicit; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
2  2
ptype: Series

0
```
<!-- /example -->

### Example 2

Attach explicit labels, then confirm `.has()` now reports `true`.

<!-- example: table/reference/shelf/label_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto labeled = scores.label().set(Shelf(pluss::make_note({"Ada", "Bo", "Cy"})));

  auto values = labeled.label().values();
  std::cout << values; std::cout << "\n";

  std::cout << labeled.label().has();
  return 0;
}
```

Output

```text
0  Ada
1  Bo
2  Cy
ptype: Note

1
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/label_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto labels = bad.label().values();
  } catch (const pluss::Error& e) {
    std::cout << "label: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
label: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::nt`](nt.md), [`Shelf::tl`](tl.md): the dedicated accessors for a
  shelf's own *payload*, as opposed to its case-label axis.
- [`DataFrame::labels`](../dataframe/labels.md): the frame-level counterpart, which adds
  multi-level naming, ordering, and codes/levels machinery on top of this 1D surface.
- [`Shelf::append`](append.md): case-label handling during concatenation depends
  directly on `.label().has()`'s corrected semantics — both operands must agree on
  whether they carry explicit labels, or it throws.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kurtosis.html">
    <span class="label">Previous</span>
    <span class="title">kurtosis</span>
  </a>
  <a class="next-link" href="land.html">
    <span class="label">Next</span>
    <span class="title">land</span>
  </a>
</div>

