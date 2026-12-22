<!-- pluss-hand-authored -->
# Note::NlpAccessor::metaphone

[Back to Note NLP Accessor API Reference](../../note_nlp_accessor_api_reference)

## Signature

```cpp
Note Note::NlpAccessor::metaphone() const
```

## Reduce Each Word To Its Pronunciation Key

`metaphone()` replaces each cell with the Metaphone key of every word it
contains: a string of consonant sounds that words which sound alike share.
`programming` becomes `PRKRMNK` and `Thompson` becomes `0MPSN` (`0` stands for
the sound of `th`). The key keeps more of a word than the four-character
[`soundex`](soundex.md) code, so it is a better fuzzy-match key for longer
words.

### The key

Each word is lowercased and read left to right by the original English
Metaphone rules:

1. A word that begins with `kn`, `gn`, `pn` or `wr` drops its first letter;
   `ae` becomes `E`, `wh` becomes `W`, and an initial `x` becomes `S`.
2. A doubled letter counts once, except `cc`.
3. Vowels are kept only at the start of the word. `b` after `m` at the end of
   a word is silent (`bomb` is `BM`).
4. Letter groups give one sound: `ph` is `F`, `sh` is `X`, `th` is `0`,
   `ch` is `X`, `ck` is `K`, `dg` before `e`, `i` or `y` is `J`,
   `c` before `i`, `e` or `y` is `S`, `tio` and `tia` are `X`, and `gh` before
   a consonant, or `gn` at the end of a word, is silent.
5. `h` is kept only before a vowel and not after `c`, `g`, `p`, `s` or `t`;
   `w` and `y` are kept only before a vowel; `q` is `K`, `v` is `F`, `x` is
   `KS`, `z` is `S`.

The key has no length limit. A separate double-Metaphone operation is not
exposed.

### Per cell

The cell is tokenized into words (letters and digits; punctuation is a
separator), each word is reduced, and the keys are joined with a single
space. A cell with no word yields an empty string.

The operation is shape-preserving and cell-independent, works on UTF-8 text
(a bytes-mode `Note` is rejected with `Note::NlpAccessor::metaphone requires a
UTF-8 text Note (not bytes)`), and returns a fresh UTF-8 `Note`. Accented
letters are folded to their base letter first (`über` is coded as `uber`,
`café` as `cafe`); a word with no ASCII letter or digit left, such as `日本語`,
has no code and is skipped, so the result is always valid UTF-8.

## Example 1: Names

```cpp
std::cout << pluss::note::print(
    pluss::make_note({"Thompson", "knight", "programming", "Pfister"})
        .nlp().metaphone())
    << "\n";
```

### Output

```text
Note(shape=[4], dim=1, numel=4, encoding=utf8)
["0MPSN", "NT", "PRKRMNK", "PFSTR"]
```

`Thompson` is `0MPSN` (`th` is `0`, the `p` is kept, the `o` drops); `knight`
is `NT` (the initial `k` and the `gh` are silent); `Pfister` is `PFSTR` (the
`p` and the `f` are both kept).

## Example 2: Multi-Word Cells

```cpp
std::cout << pluss::make_note({"quick brown fox"}).nlp().metaphone() << "\n";
```

### Output

```text
Note(shape=[1], dim=1, numel=1, encoding=utf8)
["KK BRN FKS"]
```

## Example 3: Letter Groups

```cpp
std::cout << pluss::note::print(
    pluss::make_note({"phone", "Schmidt", "bridge", "science", "Xavier", "bomb"})
        .nlp().metaphone())
    << "\n";
```

### Output

```text
Note(shape=[6], dim=1, numel=6, encoding=utf8)
["FN", "SXMTT", "BRJ", "SSNS", "SFR", "BM"]
```

`phone` is `FN`, `Schmidt` is `SXMTT`, `bridge` is `BRJ`, `science` is `SSNS`,
`Xavier` is `SFR` and `bomb` is `BM`: each group of letters gives the sound the
rules above name.

## See Also

- [`Note::NlpAccessor::soundex`](soundex.md): a fixed four-character
  "sounds-like" code.
- [`Note::NlpAccessor::to_ascii`](to_ascii.md): fold accents to
  ASCII before coding.
- [`Note::NlpAccessor::tokens`](tokens.md): the word split used per cell.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mentions.html"><span class="label">Previous</span><span class="title">mentions</span></a>
  <a class="next-link" href="min_length.html"><span class="label">Next</span><span class="title">min_length</span></a>
</div>
