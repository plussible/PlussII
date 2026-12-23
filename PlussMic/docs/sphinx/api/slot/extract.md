<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a8122bfef869 -->

# Slot::extract

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Slot::extract(std::string_view pattern, pluss::msharp::RangeView::Of<std::string_view> names =
```

## What It Does

Pulls parts out of text with a regular expression, one column per captured group.

## Parameters

| Parameter | Meaning |
|---|---|
| `pattern` | A regular expression with one group for each column wanted. |
| `names` | Column names; without them the groups are numbered. |

## Returns

A `pluss::scribble::Registry`.

## Errors

Raises `pluss::Error` when the values are not text, and when the number of names differs from the number of groups.

## Practical Examples

### Example 1

Each captured group becomes a column.

<!-- example: scribble/reference/slot/extract_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig=3", "pear=12"}));
  std::cout << data.extract("([a-z]+)=([0-9]+)") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track   | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
group_0 | Note  | 2      | [fig, pear]
group_1 | Note  | 2      | [3, 12]
========================================================================================================================
```
<!-- /example -->

### Example 2

Name the columns yourself.

<!-- example: scribble/reference/slot/extract_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig=3", "pear=12"}));
  std::cout << data.extract("([a-z]+)=([0-9]+)", {"item", "count"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
item  | Note  | 2      | [fig, pear]
count | Note  | 2      | [3, 12]
========================================================================================================================
```
<!-- /example -->

### Example 3

A row that does not match is missing.

<!-- example: scribble/reference/slot/extract_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig=3", "none"}));
  std::cout << data.extract("=([0-9]+)", {"count"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
count | Note  | 2      | [3, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: extraction needs text.

<!-- example: scribble/reference/slot/extract_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.extract("([0-9]+)") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "extract: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
extract: Slot::extract: requires Note cells
```
<!-- /example -->

## See Also

- [`nt`](nt.md): other text operations

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="exp.html">
    <span class="label">Previous</span>
    <span class="title">exp</span>
  </a>
  <a class="next-link" href="ffill.html">
    <span class="label">Next</span>
    <span class="title">ffill</span>
  </a>
</div>
