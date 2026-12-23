<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d8f61f0089f0 -->

# DataFrame::title_

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame& DataFrame::title_(std::string title)
```

## What It Does

The in-place counterpart to [`title(title)`](title.md): sets the frame's title
directly, mutating `*this` and returning a reference to it, instead of returning a
new titled frame. As with [`title()`](title.md)'s one-argument overload, this never
touches any value, dtype, feature order, or case label — only the title metadata
changes.

- `title_()` mutates and returns `*this` by reference; it never allocates a new
  `DataFrame` the way `title()`'s one-argument overload does.
- The title has no effect on the frame's own plain-text box-table rendering — see
  [`title()`](title.md)'s Example 2 for a direct demonstration.

## Parameters

**title** (`std::string`)

The title text to attach to the current frame, in place.

## Returns

`DataFrame&`
    A reference to `*this`, now carrying `title` as its title.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Set a title in place, then read it back.

<!-- example: table/reference/dataframe/title__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });

  orders.title_("sales_report");
  std::cout << orders.title() << "\n";
  return 0;
}
```

Output

```text
sales_report
```
<!-- /example -->

### Example 2

Setting a title twice keeps the last one.

<!-- example: table/reference/dataframe/title__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0}))},
  });
  frame.title_("first");
  frame.title_("second");
  std::cout << frame.title() << "\n";
  return 0;
}
```

Output

```text
second
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/title__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0}))},
  });
  DataFrame bad;
  try {
    bad.title_("first");
  } catch (const pluss::Error& e) {
    std::cout << "title_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
title_: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::title`](title.md): the non-mutating counterpart, plus the
  no-argument overload for reading the current title back.
- [`DataFrame::show`](show.md): where a frame's title becomes visible, as a
  GUI/HTML viewer window title.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="title.html">
    <span class="label">Previous</span>
    <span class="title">title</span>
  </a>
  <a class="next-link" href="tl.html">
    <span class="label">Next</span>
    <span class="title">tl</span>
  </a>
</div>

