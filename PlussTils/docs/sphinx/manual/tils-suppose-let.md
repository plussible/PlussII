# PlussTils: Values in pipelines, flow and let

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[Back to PlussTils](../index.md) · [PlussTils Core Manual](core.md)

Two small utilities wrap a value so that you can work with it in steps. `flow` wraps any value and lets you chain changes to it. `let` binds one of the core payload types, a series, a note, a timeline, a duration, or a queue, and refuses to rebind it. Use `flow` when you are shaping a value with a sequence of steps, and `let` when a value should stay fixed once it is named.

For named premises and checked derivations about Pluss values, use [`suppose`](../api/core-suppose.md).

## How it works

A `flow` accepts any type. Read it with `value()` or move the value out with `std::move(items).unwrap()`. A `let` keeps a fixed Pluss binding. Call native methods directly and use `inspect(binding)` to find its declaration.

## Worked tour

Every example is a complete program, and the output under it is copied from that program's run.

## Example 1: flow wraps any value

A `flow` box holds any type, not only the core types. This example wraps a string and reads it back, along with its length.

```cpp
#include <pluss/tils/flow.h>

#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace tils = pluss::tils;

int main() {
  // flow wraps any value, not only the core types, and the box returns the value it holds.
  auto text = tils::flow(std::string("abc"));
  std::cout << "wrapped text: " << text.value() << '\n';
  std::cout << "wrapped length: " << text.value().size() << '\n';
  return 0;
}
```

Output

```text
wrapped text: abc
wrapped length: 3
```

The box returns the string unchanged, and the length is read from the value it holds.

## Example 2: then returns a new box

`then` runs a function on the held value and returns a new box with the result. The starting box is not touched. This example doubles a value and then reads both boxes.

```cpp
#include <pluss/tils/flow.h>

#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace tils = pluss::tils;

int main() {
  // then runs the function on the held value and returns a new box. The original keeps its value.
  auto base = tils::flow(3);
  auto doubled = base.then([](int x) { return x * 2; });
  std::cout << "original still holds: " << base.value() << '\n';
  std::cout << "new box holds: " << doubled.value() << '\n';
  return 0;
}
```

Output

```text
original still holds: 3
new box holds: 6
```

The original still holds three, and the new box holds six. Every step makes a new box, so the chain never changes what you started with.

## Example 3: transform is the same as then

`transform` is a second name for the same operation. This example applies each name to the same box and compares the results.

```cpp
#include <pluss/tils/flow.h>

#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace tils = pluss::tils;

int main() {
  // transform is the same operation under a second name, so either spelling gives the same box.
  auto base = tils::flow(std::string("ab"));
  auto via_then = base.then([](const std::string& s) { return s + "cd"; });
  auto via_transform = base.transform([](const std::string& s) { return s + "cd"; });
  std::cout << "then: " << via_then.value() << '\n';
  std::cout << "transform: " << via_transform.value() << '\n';
  return 0;
}
```

Output

```text
then: abcd
transform: abcd
```

Both produce abcd. Pick one name and use it everywhere in a chain.

## Example 4: then can change the type

The type of the new box follows the function's result. This example turns a string into its length, a `size_t`.

```cpp
#include <pluss/tils/flow.h>

#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace tils = pluss::tils;

int main() {
  // The result type follows the function. A string can become a length, a number, or anything else.
  auto text = tils::flow(std::string("hello"));
  auto length = text.then([](const std::string& s) { return s.size(); });
  std::cout << "length type is size_t: " << std::is_same_v<decltype(length.value()), std::size_t&> << '\n';
  std::cout << "length: " << length.value() << '\n';
  return 0;
}
```

Output

```text
length type is size_t: 1
length: 5
```

The length is a `size_t`, read as five, so the type changed along with the value.

## Example 5: tap runs a side effect and keeps the value

`tap` runs a function on the held value for its effect, such as logging, and returns the same box. This example taps a vector and then reads its size.

```cpp
#include <pluss/tils/flow.h>

#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace tils = pluss::tils;

int main() {
  // tap runs a function on the held value and returns the same box, so the value is unchanged.
  auto items = tils::flow(std::vector<int>{1, 2, 3});
  items.tap([](const std::vector<int>& v) { std::cout << "tapped size: " << v.size() << '\n'; });
  std::cout << "value unchanged: " << items.value().size() << '\n';
  return 0;
}
```

Output

```text
tapped size: 3
value unchanged: 3
```

The tap printed the size, and the value still has three elements afterwards.

## Example 6: into converts a copy

`into<U>` converts the held value to `U` and returns a box of `U`. The original keeps its type and value. This example converts 3.7 to an integer.

```cpp
#include <pluss/tils/flow.h>

#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace tils = pluss::tils;

int main() {
  // into<U> converts the held value to U and returns a box of U. The original is kept.
  const auto ratio = tils::flow(3.7);
  const auto whole = ratio.into<int>();
  std::cout << "converted: " << whole.value() << '\n';
  std::cout << "original still holds: " << ratio.value() << '\n';
  return 0;
}
```

Output

```text
converted: 3
original still holds: 3.7
```

The converted box holds three, and the original still holds 3.7.

## Example 7: as builds a box from another type

`flow.as<To>(value)` builds a box of type `To` from a value of another type. This example builds a string from a string literal.

```cpp
#include <pluss/tils/flow.h>

#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace tils = pluss::tils;

int main() {
  // flow.as<To>(value) builds a box of To from a value of another type.
  auto from_text = tils::flow.as<std::string>("literal");
  std::cout << "built string: " << from_text.value() << '\n';
  std::cout << "built value is a std::string: " << std::is_same_v<decltype(from_text.value()), std::string&> << '\n';
  return 0;
}
```

Output

```text
built string: literal
built value is a std::string: 1
```

The box holds literal, and its type is `std::string`.

## Example 8: unwrap on a box that is about to end moves the value out

Calling `unwrap` on a box that you no longer need moves the value out without copying it. This example moves a vector out of its box.

```cpp
#include <pluss/tils/flow.h>

#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace tils = pluss::tils;

int main() {
  // Calling unwrap on a box that is about to end moves the value out, so no copy is made.
  auto items = tils::flow(std::vector<int>{4, 5, 6});
  std::vector<int> taken = std::move(items).unwrap();
  std::cout << "taken size: " << taken.size() << '\n';
  return 0;
}
```

Output

```text
taken size: 3
```

The vector has its three elements, and no copy was made.

## Example 9. Inspecting a Pluss binding

```cpp
#include <pluss/tils/let.h>

int main() {
  let scores = pluss::make_series({10.0, 20.0, 30.0});
  inspect(scores);
}
```

When compiled as `main.cpp`, this prints

```text
Type          pluss::Series
Binding       Immutable
Ownership     Owned
State         Initialized
Declared in   main.cpp
Line          4
Function      main
```

`inspect(scores)` writes to standard output. Use `inspect(scores, stream)` for another output stream. Argument-dependent lookup finds `pluss::tils::inspect`. Inspection reads metadata without cloning or printing the payload.

The binding records the constructor call site using `std::source_location`. Copy and move construction record their own locations. References retain the original location. If the compiler elides a copy, the location can point inside the factory that constructed the binding. Function names depend on the compiler. A moved source reports `Moved from`. A binding containing an undefined Pluss handle reports `Undefined`.

The declaration fixes the binding. Use `scores.mean()` to compute the mean, or make an independent working value with `auto working = *scores;`.

## Decisions

| You want | Use | Notes |
|---|---|---|
| A value you shape with several steps, of any type | `flow` | Each step returns a new box, so the starting value is kept. |
| A core payload that must stay the same once named | `let` | The name cannot be reassigned, and the payload is read-only. |
| A plain value you only read once | plain `auto` | A box adds nothing when no step is chained. |

## Pitfalls

**Expecting a flow step to change the box you started with.** Example 2 shows the starting box still holds three after the step.

**Expecting a let to be reassigned.** let_07 shows assignment is unavailable, so the name cannot be pointed at a new value.


**Expecting any type to be accepted by let.** let_08 shows an integer is refused as a payload.

## Where next

- [FlowBox and flow](../api/core-flow.md) -- the reference for the box and its operations.
- [suppose](../api/core-suppose.md) -- checked premises, derivations, and conclusions over Pluss values.
- [let](../api/core-let.md) -- the reference for the binding and its payload rules.
