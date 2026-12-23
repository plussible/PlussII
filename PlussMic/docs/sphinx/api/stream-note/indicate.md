<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ae8b514485c8 -->

# StreamNoteAccessor::indicate

[Back to StreamNoteAccessor API Reference](../../stream_note_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::StreamNoteAccessor::indicate(std::string_view delimiter = "|", std::string prefix = "") const
```

## What It Does

Reads the text of each stream as a list of items and returns one new key for each distinct item, true where the item is in the text and false elsewhere.

## Parameters

| Parameter | Meaning |
|---|---|
| `delimiter` | The text that separates the items. Default `"|"`. |
| `prefix` | The start of each new key name; the item follows. Default empty. |

## Returns

A `Catalog`

## Errors

Raises `pluss::Error` when the stream does not hold text, and when the stream was declared without a value.

## Practical Examples

### Example 1

One true-or-false key for each item that appears.

<!-- example: kindle/reference/stream_note/indicate_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"red|blue", "blue", "green|red"}));
  std::cout << data.nt().indicate() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [blue, green, red]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
blue                     | Series       | Series[bool]     | 3       | [true, true, false]                              
green                    | Series       | Series[bool]     | 3       | [false, false, true]                             
red                      | Series       | Series[bool]     | 3       | [true, false, true]                              
========================================================================================================================
```
<!-- /example -->

### Example 2

Another delimiter between the items.

<!-- example: kindle/reference/stream_note/indicate_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"red,blue", "blue", "green,red"}));
  std::cout << data.nt().indicate(",") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [blue, green, red]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
blue                     | Series       | Series[bool]     | 3       | [true, true, false]                              
green                    | Series       | Series[bool]     | 3       | [false, false, true]                             
red                      | Series       | Series[bool]     | 3       | [true, false, true]                              
========================================================================================================================
```
<!-- /example -->

### Example 3

A prefix for the new key names.

<!-- example: kindle/reference/stream_note/indicate_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"red|blue", "blue", "green|red"}));
  std::cout << data.nt().indicate("|", "is_") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [is_blue, is_green, is_red]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
is_blue                  | Series       | Series[bool]     | 3       | [true, true, false]                              
is_green                 | Series       | Series[bool]     | 3       | [false, false, true]                             
is_red                   | Series       | Series[bool]     | 3       | [true, false, true]                              
========================================================================================================================
```
<!-- /example -->

### Example 4

A stream of numbers is not text, so the call raises.

<!-- example: kindle/reference/stream_note/indicate_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.nt().indicate() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "indicate: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
indicate: Stream::indicate: expected Note payload
```
<!-- /example -->

## See Also

- [`StreamNoteAccessor`](../../stream_note_accessor_api_reference)
