<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7ef0600c2f1e -->

# Shelf::named

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
bool Shelf::named() const
```

## What It Does

Reports whether the shelf currently has a name attached — the safe way to check before
calling [`name()`](name.md)'s getter overload, which throws on an unnamed shelf.

- Guards [`name()`](name.md)'s getter overload, which throws
  `"Shelf::name: name is not set"` on an unnamed shelf.
- Reports `false` again after [`unname()`](unname.md).
- Non-mutating; simply inspects the shelf's current state.

## Parameters

`None`

## Returns

`bool`
    `true` if a name is attached (via [`name(value)`](name.md)), `false` otherwise
    (including on a freshly constructed shelf, or one that had its name removed via
    [`unname()`](unname.md)).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A freshly constructed shelf reports `false`.

<!-- example: table/reference/shelf/named_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));

  std::cout << balance.named();
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 2

After attaching a name, `named()` reports `true`, and the getter no longer throws.

<!-- example: table/reference/shelf/named_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  auto named_balance = balance.name("balance");

  std::cout << named_balance.named();

  if (named_balance.named()) {
    std::cout << named_balance.name();
  }
  return 0;
}
```

Output

```text
1balance
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/named_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  Shelf bad;
  try {
    std::cout << bad.named();
  } catch (const pluss::Error& e) {
    std::cout << "named: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
named: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::name`](name.md): the getter/setter pair this method guards.
- [`Shelf::unname`](unname.md): removes an attached name, after which `named()` reports
  `false` again.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="name.html">
    <span class="label">Previous</span>
    <span class="title">name</span>
  </a>
  <a class="next-link" href="ncases.html">
    <span class="label">Next</span>
    <span class="title">ncases</span>
  </a>
</div>

