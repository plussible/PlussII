<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eb2d5db76c5c -->

# DataFrameNoteAccessor::casefold

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::casefold() const
```

## What It Does

Produces a case-insensitive-comparison form of every selected text feature's
cells — conceptually similar to [`lower()`](lower.md), but intended
specifically as a normalization step *before equality comparison*, not as a
display transform. The distinction matters in full Unicode case handling:
true Unicode case folding can differ from a simple lowercase mapping for
certain characters (the canonical example is German `ß`, which case-folds to
`ss` rather than lowercasing to itself) — `casefold()` is the method that's
supposed to get that right, where `lower()` is not.

```{important} This build's actual behavior
`casefold()`'s Unicode-aware folding (handling cases like `ß` -> `ss`) is
only active when this build links the optional Unicode backend (GNU
libunistring). Without it, `casefold()` falls back to being **functionally
identical to [`lower()`](lower.md)** — same output, same ASCII-only
guarantees. On plain ASCII input, `casefold()` and `lower()` always produce
the same result regardless of build configuration, since ASCII case mapping
has no folding-vs-lowering distinction to begin with. Confirm your build's
Unicode support before relying on the two methods actually diverging.
```

Like every method on this accessor, `casefold()` applies to **every feature
the accessor was built with** in one call — see [`strip()`](strip.md) for
the shared mechanic and how null cells pass through unaffected.

- Applies to every feature the accessor was built with, in one call — see
  [`strip()`](strip.md)'s Notes for the mechanics shared by every method on
  this accessor.
- A null cell on input stays null on output.
- Reach for `casefold()`, not `lower()`, whenever the goal is a
  case-insensitive *comparison* — even though the two currently produce
  identical output on ASCII text in every build, `casefold()` states the
  intent explicitly and is the one that picks up full Unicode folding
  automatically if this build's Unicode backend changes.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with every selected feature's text case-folded.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Case-fold a mixed-case text feature.

<!-- example: table/reference/dataframe_note/casefold_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto roles_a = DataFrame({
      {"role", Shelf(pluss::make_note({"MEMBER", "Guest", "Admin"}))},
  });
  std::cout << roles_a; std::cout << "\n";

  auto folded = roles_a.nt().casefold();
  std::cout << folded; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
     | role  
-------------
0    | MEMBER
1    | Guest 
2    | Admin 
-------------
[3 cs x 1 feat]
=============
     | role  
-------------
0    | member
1    | guest 
2    | admin 
-------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The actual motivating use case: normalize two differently-cased frames before comparing them, instead of comparing the raw text directly.

<!-- example: table/reference/dataframe_note/casefold_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto roles_a = DataFrame({
      {"role", Shelf(pluss::make_note({"MEMBER", "Guest", "Admin"}))},
  });
  auto roles_b = DataFrame({
      {"role", Shelf(pluss::make_note({"member", "GUEST", "admin"}))},
  });

  auto raw_eq = roles_a.eq(roles_b);
  std::cout << raw_eq; std::cout << "\n";

  auto folded_eq = roles_a.nt().casefold().eq(roles_b.nt().casefold());
  std::cout << folded_eq; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | role 
------------
0    | false
1    | false
2    | false
------------
[3 cs x 1 feat]
===========
     | role
-----------
0    | true
1    | true
2    | true
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_note/casefold_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto roles_a = DataFrame({
      {"role", Shelf(pluss::make_note({"MEMBER", "Guest", "Admin"}))},
  });
  DataFrame bad;
  try {
    auto folded = bad.nt().casefold();
  } catch (const pluss::Error& e) {
    std::cout << "casefold: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
casefold: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::lower`](lower.md): the plain lowercase display
  transform this method is easy to confuse with.
- [`DataFrame::eq`](../dataframe/eq.md): the comparison this method is
  usually a normalization step for.
- [`DataFrameNoteAccessor::titlecase`](titlecase.md): a display-oriented case
  transform, not a comparison-oriented one.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="chars.html">
    <span class="label">Next</span>
    <span class="title">chars</span>
  </a>
</div>

