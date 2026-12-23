<!-- pluss-hand-authored -->

# ShelfLabelAccessor::repeated

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::repeated() const
```

## What It Does

Marks every row `true` whose case-label value occurs more than once anywhere
in the shelf — including its *first* occurrence, unlike
[`duplicated()`](duplicated.md), which spares one occurrence (by default,
the first). A value that never repeats is `false` everywhere it appears.

- Unlike [`duplicated()`](duplicated.md), there's no `keep_first`/`keep_last`
  option here — every occurrence of a repeated value is marked, with no
  exception.
- The result carries the same case labels as `*this`.

## Parameters

`None`

## Returns

`Shelf`
    A `Bool` shelf, one entry per row, `display_name` `"repeated"`,
    displayed against the same case labels as `*this`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Mark repeats on the case labels — every occurrence, not just the extras.

<!-- example: table/reference/shelf_label/repeated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto out = tagged.label().repeated();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
 east  true
 west  false
 east  true
north  false
Name: repeated, ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/repeated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  Shelf bad;
  try {
    auto out = bad.label().repeated();
  } catch (const pluss::Error& e) {
    std::cout << "repeated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
repeated: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/repeated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));

  auto out = tagged.label().repeated();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
north  false
 east  true
 west  false
 east  true
Name: repeated, ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::duplicated`](duplicated.md): spares one occurrence
  of each repeated value (first, by default).

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="range.html">
    <span class="label">Previous</span>
    <span class="title">range</span>
  </a>
  <a class="next-link" href="reset.html">
    <span class="label">Next</span>
    <span class="title">reset</span>
  </a>
</div>

