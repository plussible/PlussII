# `pluss::tils::let`

[Back to Core Utilities](core.md) · [Core Utilities API Reference](../api_reference.md)

Include `<pluss/tils/let.h>` or `<pluss/tils.h>` and compile with C++20. Use `let` or `pluss::tils::let` to bind a Series, Note, Timeline, Duration or Queue. Define `PLUSSTILS_NO_GLOBAL_LET` before including Pluss headers to keep only the qualified spelling.

## Inspect a declaration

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

## Working with values

```cpp
let scores = pluss::make_series({10.0, 20.0, 30.0});
auto average = scores.mean();  // pluss::Series
let total = scores.sum();      // another immutable binding
auto working = *scores;        // isolated Series for editing
working.mul_(2.0);             // scores still contains 10, 20 and 30
```

Use dot syntax for supported native methods. Reassignment and in-place methods ending in `_` are unavailable through the dot interface. For unsupported overloads, use a local value such as `working` above. Use the existing Pluss validation API for checks.

Binding and copying isolate mutable storage. Immutable Note lanes can be shared. Forwarded operations that can expose writable handles use snapshots, which can copy entire arrays. Metadata such as `numel()` reads directly. Keep the binding alive while using borrowed metadata such as `sizes()`. Keep a named snapshot alive while using pointers or views into it. The temporary behind `->` expires at the end of the expression.
