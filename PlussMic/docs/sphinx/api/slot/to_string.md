<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: adfc335854d0 -->

# Slot::to_string

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
std::string pluss::scribble::Slot::to_string() const
```

## What It Does

Returns the same compact preview you see when you stream a Slot or pass it to
`OutputEngine::writelnf`. Each row pairs a position with its value. Long slots
show the first and last rows with an ellipsis between them. The footer identifies
the payload type and includes the slot's name when it has one, as with a track
selected from a Registry.

## Parameters

None.

## Returns

A `std::string` containing the preview, with no trailing newline.

## Errors

A value declared without data is described as undefined.

## Practical Examples

### Example 1

Numbers.

<!-- example: scribble/reference/slot/to_string_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
3  1
4  5
ptype: Series
```
<!-- /example -->

### Example 2

Text and missing values.

<!-- example: scribble/reference/slot/to_string_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.to_string() << "\n";
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << gaps.to_string() << "\n";
  return 0;
}
```

Output

```text
0  fig
1  apple
2  fig
ptype: Note
0  3
1  NULL
2  4
ptype: Series
```
<!-- /example -->

### Example 3

A mixed slot shows the numeric and text values on separate rows. The footer
lists the payload types in the order they first appear. Streaming the slot
uses the same preview text.

<!-- example: scribble/reference/slot/to_string_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig"});
  std::cout << data.to_string() << "\n";
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
0  1.5
1  fig
ptype: Mixed (Series, Note)
0  1.5
1  fig
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 4

A value declared without data says so instead of raising.

<!-- example: scribble/reference/slot/to_string_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
Slot <undefined>
```
<!-- /example -->

## See Also

- [`to_json`](to_json.md): the JSON form
- [`info`](info.md): a short summary

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_json.html">
    <span class="label">Previous</span>
    <span class="title">to_json</span>
  </a>
  <a class="next-link" href="top.html">
    <span class="label">Next</span>
    <span class="title">top</span>
  </a>
</div>
