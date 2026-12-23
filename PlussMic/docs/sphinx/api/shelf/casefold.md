<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5ae0bc5b0e7a -->

# Shelf::casefold

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::casefold() const
```

## What It Does

Produces a case-insensitive-comparison form of a `Note` (string) shelf's text —
conceptually similar to [`lower()`](lower.md), but intended specifically as a
normalization step **before equality comparison**, not as a display transform. True
Unicode case folding can differ from a simple lowercase mapping for certain
characters (the canonical example is German `ß`, which case-folds to `ss` rather
than lowercasing to itself).

```{important} This build's actual behavior
`casefold()`'s Unicode-aware folding is only active when this build links the
optional Unicode backend (GNU libunistring). Without it, `casefold()` falls back to
being functionally identical to [`lower()`](lower.md). On plain ASCII input, the two
always produce the same result regardless of build configuration.
```

Requires the shelf to be `Note`-kind — calling it on a numeric or other kind of
shelf throws.

- A null cell on input stays null on output.
- Reach for `casefold()`, not `lower()`, whenever the goal is a case-insensitive
  *comparison* — even though the two produce identical output on ASCII text in every
  build, `casefold()` states the intent explicitly and picks up full Unicode folding
  automatically if this build's Unicode support changes.
- See [`DataFrameNoteAccessor::casefold`](../dataframe-note/casefold.md) for the
  multi-feature counterpart and a worked comparison example.

## Parameters

`None`

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as `*this`, holding the case-folded text.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Case-fold mixed-case text.

<!-- example: table/reference/shelf/casefold_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto roles = Shelf(pluss::make_note({"MEMBER", "Guest", "Admin"}));
  auto out = roles.casefold();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  member
1  guest
2  admin
ptype: Note
```
<!-- /example -->

### Example 2

Calling it on a non-`Note` shelf throws.

<!-- example: table/reference/shelf/casefold_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.casefold();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::casefold: expected Note payload
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/casefold_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto roles = Shelf(pluss::make_note({"MEMBER", "Guest", "Admin"}));
  Shelf bad;
  try {
    auto out = bad.casefold();
  } catch (const pluss::Error& e) {
    std::cout << "casefold: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
casefold: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::lower`](lower.md): the plain lowercase display transform this method is
  easy to confuse with.
- [`Shelf::eq`](eq.md): the comparison this method is usually a normalization step
  for.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bucketize.html">
    <span class="label">Previous</span>
    <span class="title">bucketize</span>
  </a>
  <a class="next-link" href="cast.html">
    <span class="label">Next</span>
    <span class="title">cast</span>
  </a>
</div>

