<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5998f5976846 -->

# Shelf::name

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
std::string Shelf::name() const
Shelf Shelf::name(std::string value) const
```

## What It Does

Two overloads, chosen by whether an argument is passed: the zero-argument form is a
**getter** that reads the shelf's currently attached name; the one-argument form is a
**setter** that returns a new shelf with a name attached, leaving the original
unmodified. This name is presentation metadata used for labeling and identification (for
example, [`ShelfPlotAccessor`](../../shelf_plot_api_reference)'s chart methods use it to
label axes and legends when wrapping a `Shelf` into a chart) — it is not schema truth the
way a `DataFrame` feature name is, and it never affects the shelf's own values.

```{important} The getter throws if no name is set — check named() first
Unlike many "get the current X" accessors that return a default or empty value when
nothing has been set, `name()` (the getter) throws `"Shelf::name: name is not set"` if
the shelf has no name attached. Always check [`named()`](named.md) first (or catch the
exception) before calling the getter on a shelf that might be unnamed.
```

- The getter throws `"Shelf::name: name is not set"` on an unnamed shelf — check
  [`named()`](named.md) first, or catch the exception.
- The setter throws `"Shelf::name(value): name must not be empty"` on an empty string.
- Both overloads are non-mutating; the setter always returns a new `Shelf`.
- This is presentation metadata, not schema — it never affects the shelf's own values or
  comparisons between shelves.

## Parameters

**value** (`std::string`, setter overload only)

The name to attach. Must be non-empty — passing an empty string throws
`"Shelf::name(value): name must not be empty"`.

## Returns

For the getter: `std::string`
    The shelf's currently attached name.

For the setter: `Shelf`
    A new shelf with `value` attached as its name; the values and any other metadata
    (validity mask, row labels) are carried over unchanged.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Attach a name, then read it back.

<!-- example: table/reference/shelf/name_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  auto named_balance = balance.name("balance");

  std::cout << named_balance.name();
  return 0;
}
```

Output

```text
balance
```
<!-- /example -->

### Example 2

Calling the getter on an unnamed shelf throws.

<!-- example: table/reference/shelf/name_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  try {
    auto bad = balance.name();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::name: name is not set
```
<!-- /example -->

### Example 3

An empty name throws immediately.

<!-- example: table/reference/shelf/name_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  try {
    auto bad = balance.name("");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::name(value): name must not be empty
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/name_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  Shelf bad;
  try {
    auto named_balance = bad.name("balance");
  } catch (const pluss::Error& e) {
    std::cout << "name: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
name: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::named`](named.md): check whether a name is attached without risking the
  getter's throw.
- [`Shelf::unname`](unname.md): remove an attached name.
- [`Shelf::plot`](plot.md): chart methods use a shelf's name to label axes and legends
  when one is set.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mul.html">
    <span class="label">Previous</span>
    <span class="title">mul</span>
  </a>
  <a class="next-link" href="named.html">
    <span class="label">Next</span>
    <span class="title">named</span>
  </a>
</div>

