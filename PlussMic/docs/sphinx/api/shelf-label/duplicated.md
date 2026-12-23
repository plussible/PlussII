<!-- pluss-hand-authored -->

# ShelfLabelAccessor::duplicated

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::duplicated(bool keep_first = true, bool keep_last = false) const
```

## What It Does

Marks each row `true` if its case-label value has already appeared earlier
(or, with `keep_last = true`, will appear later) among the rows sharing that
value — `false` for the first (or, with `keep_last`, the last) occurrence of
every distinct value, and `false` for any value that never repeats at all.

- `keep_first` and `keep_last` cannot both be `true`.
- Unlike [`repeated()`](repeated.md), a value that occurs more than once
  still has exactly one `false` row (its spared occurrence) here.
- The result carries the same case labels as `*this`, unlike
  [`distinct()`](distinct.md)/[`freq()`](freq.md), whose results print with a
  plain default index.

## Parameters

**keep_first** (`bool`, default `true`)

If `true`, the first occurrence of each repeated value is `false` (not marked
duplicate); every later occurrence is `true`.

**keep_last** (`bool`, default `false`)

If `true`, the *last* occurrence is spared instead; every earlier one is
`true`. Cannot be combined with `keep_first = true`.

## Returns

`Shelf`
    A `Bool` shelf, one entry per row, `display_name` `"duplicated"`,
    displayed against the same case labels as `*this`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Mark duplicates on the case labels, with one repeated value.

<!-- example: table/reference/shelf_label/duplicated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto out = tagged.label().duplicated();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
 east  false
 west  false
 east  true
north  false
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 2

Spare the *last* occurrence instead of the first.

<!-- example: table/reference/shelf_label/duplicated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  auto out2 = tagged.label().duplicated(false, true);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
 east  true
 west  false
 east  false
north  false
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 3

Pass `keep_first = true` together with `keep_last = true` to see the call throw.

<!-- example: table/reference/shelf_label/duplicated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  try {
    auto bad = tagged.label().duplicated(true, true);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::duplicated: keep_first and keep_last cannot both be true
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/duplicated_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  Shelf bad;
  try {
    auto out = bad.label().duplicated();
  } catch (const pluss::Error& e) {
    std::cout << "duplicated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duplicated: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::repeated`](repeated.md): marks **every** occurrence
  of a repeated value `true`, with no spared occurrence.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="distinct.html">
    <span class="label">Previous</span>
    <span class="title">distinct</span>
  </a>
  <a class="next-link" href="fillnull.html">
    <span class="label">Next</span>
    <span class="title">fillnull</span>
  </a>
</div>

