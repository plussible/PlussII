<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0427c81c9d26 -->

# Shelf::info

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
void Shelf::info() const
void Shelf::info(std::ostream& os) const
```

## What It Does

Writes the same metadata summary [`info_string()`](info_string.md) builds — name, payload
kind, dtype, row count, valid/null breakdown — straight to a stream, with a trailing
newline appended. `info()` (no arguments) writes to `std::cout`; `info(os)` writes to
whatever stream you provide. Both are pure conveniences over
`os << shelf.info_string() << '\n'`.

- Both overloads are a thin convenience over
  [`info_string()`](info_string.md): `os << shelf.info_string() << '\n'`.
- Unlike [`info_string()`](info_string.md)'s returned string, the stream output *does* end
  with a trailing newline.
- Metadata only — like `info_string()`, this never renders the shelf's actual row values.
  Use [`to_string()`](to_string.md) for that.

## Parameters

**os** (`std::ostream&`, `info(os)` overload only)

The destination stream. Defaults to `std::cout` for the no-argument overload.

## Returns

`void`
    Writes to the stream as a side effect; produces no return value.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`info()` with no arguments writes the summary to `std::cout`.

<!-- example: table/reference/shelf/info_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  scores.info();
  std::cout << scores << "\n";
  return 0;
}
```

Output

```text
Shelf Info
Name: <unnamed>
Kind: Series
Dtype: float64
Cases: 3
Non-Null Cases: 3
Null Cases: 0
0  10
1  20
2  30
ptype: Series
```
<!-- /example -->

### Example 2

`info(os)` writes to any stream — useful for capturing the summary into a `std::ostringstream`, a log file stream, or similar, rather than the console.

<!-- example: table/reference/shelf/info_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  std::ostringstream captured;
  scores.info(captured);
  std::cout << "[" << captured.str() << "]";
  return 0;
}
```

Output

```text
[Shelf Info
Name: <unnamed>
Kind: Series
Dtype: float64
Cases: 3
Non-Null Cases: 3
Null Cases: 0
]
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/info_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    bad.info();
  } catch (const pluss::Error& e) {
    std::cout << "info: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
info: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::info_string`](info_string.md): the same summary, returned as a `std::string`
  instead of written to a stream — see that page for the exact field-by-field format.
- [`Shelf::to_string`](to_string.md): render the shelf's actual row values, rather than
  metadata.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="indicate.html">
    <span class="label">Previous</span>
    <span class="title">indicate</span>
  </a>
  <a class="next-link" href="info_string.html">
    <span class="label">Next</span>
    <span class="title">info_string</span>
  </a>
</div>

