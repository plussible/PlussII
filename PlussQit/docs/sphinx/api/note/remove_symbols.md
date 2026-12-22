<!-- pluss-hand-authored -->
# Note::remove_symbols

[Back to Note API Reference](../../note_api_reference)

## Signature

```cpp
Note Note::remove_symbols() const
```

## Delete Punctuation, Symbols And Control Characters From Every Cell

`remove_symbols()` returns a new `Note`, same shape as the input, keeping
letters, digits and whitespace. Everything else is deleted: ASCII
punctuation (`!`, `#`, `%`, `_`, `-`, `.`, …), ASCII control bytes (`\t`,
`\n`, other C0 controls), and the Unicode punctuation and symbol categories
(curly quotes, dashes, `€`, `×`, `™`, emoji) together with the C1 control
characters.

It is a superset of [`remove_punctuation`](remove_punctuation.md): it also
strips control characters and non-ASCII symbols. Accented and non-Latin
letters survive. To drop everything that is not a letter or digit, use
[`keep_alnum`](keep_alnum.md) (which also drops whitespace).

`remove_symbols` is shape-preserving, cell-independent, and returns a fresh
`Note`. Nothing is trimmed or collapsed.

## Example 1: A Batch

```cpp
std::cout << pluss::note::print(
    pluss::make_note({"100% (sure)!", "a_b-c", "café #9"}).remove_symbols())
    << "\n";
```

### Output

```text
Note(shape=[3], dim=1, numel=3, encoding=utf8)
["100 sure", "abc", "café 9"]
```

## Example 2: Non-ASCII Letters Are Kept, Symbols Are Not

```cpp
const pluss::Note n = pluss::make_note({"café — résumé €5 😀"}).remove_symbols();
std::cout << n << "\n";
```

### Output

```text
Note(shape=[1], dim=1, numel=1, encoding=utf8)
["café  résumé 5 "]
```

The accented letters stay; the em dash, the euro sign and the emoji are
punctuation or symbols and are removed. Spaces around them are kept.

## See Also

- [`Note::remove_punctuation`](remove_punctuation.md): the same idea without
  also stripping ASCII control bytes.
- [`Note::keep_alnum`](keep_alnum.md): keep only letters and digits (drops
  whitespace and non-ASCII).
- [`Note::keep_printable`](keep_printable.md): keep only visible ASCII.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="remove_suffix.html">
    <span class="label">Previous</span>
    <span class="title">remove_suffix</span>
  </a>
  <a class="next-link" href="repeat.html">
    <span class="label">Next</span>
    <span class="title">repeat</span>
  </a>
</div>
