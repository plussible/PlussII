<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b44f43aadb0d -->

# Shelf::scribbelize

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
pluss::scribble::Slot Shelf::scribbelize()
```

## What It Does

Turns the shelf into a `pluss::scribble::Slot` holding the same values, so the slot surface can be used on them. The shelf is unchanged.

## Parameters

`None`

## Returns

`pluss::scribble::Slot`
    A slot with the same values as the shelf.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Call the simplest overload.

<!-- example: table/reference/shelf/scribbelize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = pluss::table::Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto out = shelf.scribbelize();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  30
ptype: Series
```
<!-- /example -->

### Example 2

A text shelf becomes a slot of text.

<!-- example: table/reference/shelf/scribbelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b", "c"}));
  auto slot = t.scribbelize();
  std::cout << slot << "\n";
  return 0;
}
```

Output

```text
0  a
1  b
2  c
ptype: Note
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/scribbelize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b", "c"}));
  Shelf bad;
  try {
    auto slot = bad.scribbelize();
  } catch (const pluss::Error& e) {
    std::cout << "scribbelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scribbelize: Slot::from_shelf: the shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also



<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scan.html">
    <span class="label">Previous</span>
    <span class="title">scan</span>
  </a>
  <a class="next-link" href="se.html">
    <span class="label">Next</span>
    <span class="title">se</span>
  </a>
</div>

