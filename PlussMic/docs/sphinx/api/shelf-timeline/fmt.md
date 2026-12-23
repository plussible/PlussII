<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::fmt

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::fmt(std::string_view pattern) const
```

## What It Does

Replaces the bound shelf with a custom text representation built from
`pattern`, as a `Note` `Series`.

- `pattern` cannot be empty.
- `%f` always emits all 9 nanosecond digits, zero-padded — there's no way to
  ask for fewer digits (e.g. milliseconds only) directly; slice the resulting
  text with [`ShelfNoteAccessor`](../shelf-note/chars.md) methods if fewer
  digits are needed.
- `%z` always renders as a signed `HH:MM` offset (e.g. `"+00:00"`), never the
  bare `"Z"` suffix some ISO-8601 tooling uses for UTC.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.
- A `NaT` row (or one already null on the underlying shelf) displays as
  `"NULL"`, regardless of `pattern`.

## Parameters

**pattern** (`std::string_view`)

A `strftime`-style format string. Recognized tokens: `%Y` (4-digit year),
`%m`/`%d` (2-digit month/day), `%H`/`%M`/`%S` (2-digit hour/minute/second),
`%f` (9-digit zero-padded nanoseconds), `%z` (UTC offset as `+HH:MM`/`-HH:MM` —
never a bare `Z`), `%a`/`%A` (abbreviated/full weekday name), `%b`/`%B`
(abbreviated/full month name), and `%%` (a literal `%`). Any other `%`
sequence, or any character outside a `%` token, is copied through literally.
Cannot be empty.

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as the bound shelf, holding each
    row's text rendered per `pattern`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Format every row with a custom pattern.

<!-- example: table/reference/shelf_timeline/fmt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-02-29T23:45:00Z",
      "2024-07-06T14:00:00Z",
  }));
  auto out = events.tl().fmt("%d %b %Y");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  31 Jan 2024
1  29 Feb 2024
2  06 Jul 2024
ptype: Note
```
<!-- /example -->

### Example 2

Combine `%f` and `%z` to reproduce [`iso()`](iso.md)'s pattern by hand.

<!-- example: table/reference/shelf_timeline/fmt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sub = Shelf(pluss::make_timeline({"2024-01-31T09:15:30.123456789Z"}));
  auto out2 = sub.tl().fmt("%Y-%m-%dT%H:%M:%S.%f%z");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2024-01-31T09:15:30.1~
ptype: Note
```
<!-- /example -->

### Example 3

An empty pattern throws.

<!-- example: table/reference/shelf_timeline/fmt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-02-29T23:45:00Z",
      "2024-07-06T14:00:00Z",
  }));
  try {
    auto bad = events.tl().fmt("");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::tl().fmt: pattern cannot be empty
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/fmt_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-02-29T23:45:00Z",
      "2024-07-06T14:00:00Z",
  }));
  Shelf bad;
  try {
    auto out = bad.tl().fmt("%d %b %Y");
  } catch (const pluss::Error& e) {
    std::cout << "fmt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fmt: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::iso`](iso.md): a fixed ISO-8601-with-offset
  pattern, equivalent to `fmt("%Y-%m-%dT%H:%M:%S.%f%z")`.
- [`ShelfTimelineAccessor::weekday_name`](weekday_name.md),
  [`ShelfTimelineAccessor::month_name`](month_name.md): pre-built
  single-field text conveniences.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="floor.html">
    <span class="label">Previous</span>
    <span class="title">floor</span>
  </a>
  <a class="next-link" href="hour.html">
    <span class="label">Next</span>
    <span class="title">hour</span>
  </a>
</div>

