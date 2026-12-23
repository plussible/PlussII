<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e02e3537b59e -->

# StreamNoteAccessor::findall

[Back to StreamNoteAccessor API Reference](../../stream_note_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::StreamNoteAccessor::findall(std::string_view pattern) const
pluss::kindle::Catalog pluss::kindle::StreamNoteAccessor::findall(std::string_view pattern, const pluss::table::TextOptions& options) const
```

## What It Does

Finds every match of a pattern in the text of each stream and returns the matches as new keys named `match_0`, `match_1`, ...: the first match of each text under the first key, the second under the next, and so on. A text with fewer matches leaves the later keys missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `pattern` | The regular expression to find. |
| `options` | The one-argument form reads `pattern` as a regular expression. With a `TextOptions` the pattern is plain text unless `regex` is true; `case_sensitive` (default true) and `limit` (the most matches for each text; `-1`, the default, keeps all) apply. The new keys are always named `match_N`. |

## Returns

A `Catalog`

## Errors

Raises `pluss::Error` when the stream does not hold text, and when the stream was declared without a value.

## Practical Examples

### Example 1

Finds every run of digits.

<!-- example: kindle/reference/stream_note/findall_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a1b22", "c333", "none"}));
  std::cout << data.nt().findall("[0-9]+") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [match_0, match_1]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
match_0                  | Note         | Note             | 3       | [1, 333, NULL]                                   
match_1                  | Note         | Note             | 3       | [22, NULL, NULL]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

Finds letters without regard to case.

<!-- example: kindle/reference/stream_note/findall_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"aBc", "Dd1"}));
  std::cout << data.nt().findall("[a-c]", {.regex = true, .case_sensitive = false}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [match_0, match_1, match_2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
match_0                  | Note         | Note             | 2       | [a, NULL]                                        
match_1                  | Note         | Note             | 2       | [B, NULL]                                        
match_2                  | Note         | Note             | 2       | [c, NULL]                                        
========================================================================================================================
```
<!-- /example -->

### Example 3

Limits how many matches are kept for each text.

<!-- example: kindle/reference/stream_note/findall_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a1b22c333", "x9"}));
  std::cout << data.nt().findall("[0-9]+", {.regex = true, .limit = 2}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [match_0, match_1]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
match_0                  | Note         | Note             | 2       | [1, 9]                                           
match_1                  | Note         | Note             | 2       | [22, NULL]                                       
========================================================================================================================
```
<!-- /example -->

### Example 4

A pattern that does not match anything gives no match keys.

<!-- example: kindle/reference/stream_note/findall_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"abc", "def"}));
  std::cout << data.nt().findall("[0-9]+") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=0
keys: []
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
========================================================================================================================
```
<!-- /example -->

### Example 5

A stream of numbers is not text, so the call raises.

<!-- example: kindle/reference/stream_note/findall_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.nt().findall("[0-9]+") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "findall: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
findall: Stream::nt().findall: expected Note payload
```
<!-- /example -->

## See Also

- [`StreamNoteAccessor`](../../stream_note_accessor_api_reference)
