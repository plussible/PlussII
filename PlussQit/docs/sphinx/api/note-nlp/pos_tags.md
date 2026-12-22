<!-- pluss-hand-authored -->
# Note::NlpAccessor::pos_tags

[Back to Note NLP Accessor API Reference](../../note_nlp_accessor_api_reference)

## Signature

```cpp
TokenBatch Note::NlpAccessor::pos_tags() const
```

## Attach Lightweight Part-Of-Speech Tags

`pos_tags()` word-tokenizes each cell and emits `token/tag` strings with Penn Treebank tags (`DT`, `IN`, `NN`, `NNS`, `NNP`, `VB`, `VBD`, `VBG`, `VBN`, `VBP`, `VBZ`, `JJ`, `RB`, `PRP`, `CC`, `TO`, `MD`, `CD` and the other closed-class tags). Closed-class words (determiners, prepositions, pronouns, auxiliaries, conjunctions) come from a fixed lexicon; open-class words take the roles their English word lists and inflections allow, and the words around them choose between the roles (after a determiner a noun, after `to` or a modal a verb, after a form of `have` or `be` a participle). A capital letter that is not the start of a sentence marks a proper noun.

The tagger is deterministic and local, with no model file. It chooses from the neighbouring tags alone, so a word whose role depends on the rest of the sentence can take the wrong tag.

The result is a closed `TokenBatch`. `tokens()` is one rank-1 Text Note containing every emitted token in row-major cell order; `offsets()` is a rank-1 Int64 Note of length `receiver.numel() + 1`. Cell `r` owns the half-open token range `[offsets[r], offsets[r + 1])`. Empty cells therefore retain an empty range rather than disappearing. Tokens never cross a cell boundary.

An undefined receiver produces a defined structural batch whose token Note is undefined and whose offsets are `[0]`. An empty defined receiver produces an empty token Note and one zero offset per logical boundary. Bool, Int64, Float64, and Bytes receivers are rejected because this operation requires UTF-8 Text cells.

The implementation processes cells independently and preserves their order. Its work is linear in the input bytes plus any ordering or ranking step described above; returned text is owned by the result, so it remains valid after the receiver or temporary accessor leaves scope.

## Example 1: Representative Input And Exact Boundaries

```cpp
const auto lexical = pluss::note::make({
    "Alice visited New York. Bob is running quickly!",
    "The systems were tested and studies improved."});
const auto result = lexical.nlp().pos_tags();
std::cout << "tokens=" << pluss::note::print(result.tokens()) << '\n';
std::cout << "offsets=[";
for (std::size_t i = 0; i < result.offsets().integers().size(); ++i)
  std::cout << (i ? ", " : "") << result.offsets().integers()[i];
std::cout << "]\n";
```

### Output

```text
tokens=Note(shape=[15], dim=1, numel=15, encoding=utf8)
["Alice/NNP", "visited/VBD", "New/NNP", "York/NNP", "Bob/NNP", "is/VBZ", "running/VBG", "quickly/RB", "The/DT", "systems/NNS", "were/VBD", "tested/VBN", "and/CC", "studies/VBZ", "improved/VBN"]
offsets=[0, 8, 15]
```

For a `TokenBatch`, the offsets above are part of the result, not display metadata: they are what reconstruct the ragged sequence belonging to each source cell. For a shape-preserving Note, the printed shape confirms that analysis did not reduce or flatten the receiver.

## Example 2: Absence And Dtype Validation

```cpp
const auto absent = pluss::note::undefined().nlp().pos_tags();
std::cout << "tokens-defined=" << std::boolalpha
          << absent.tokens().defined() << " offset0="
          << absent.offsets().integers()[0] << '\n';
try {
  (void)pluss::note::make({true}).nlp().pos_tags();
} catch (const pluss::Error&) {
  std::cout << "Bool: rejected\n";
}
```

### Output

```text
tokens-defined=false offset0=0
Bool: rejected
```

## Example 3: A Full Sentence

Closed-class words, a proper noun mid-sentence, adjectives before a noun, and a verb after a noun.

```cpp
const auto text = pluss::note::make("The quick brown fox jumps over the lazy dog near Berlin.");
const auto result = text.nlp().pos_tags();
for (std::int64_t i = 0; i < result.tokens().numel(); ++i)
  std::cout << result.tokens().at(i) << (i + 1 < result.tokens().numel() ? " " : "\n");
```

### Output

```text
The/DT quick/JJ brown/JJ fox/NN jumps/VBZ over/IN the/DT lazy/JJ dog/NN near/IN Berlin/NNP
```

## Example 4: The Same Word In Two Roles

`report` is a noun after `The` and a verb after `They`; `lists` is a verb after a noun and `plans` is a plural noun after a verb; `training` after `is` is a participle.

```cpp
const auto text = pluss::note::make({"The report lists plans.", "They report plans.", "The model is training."});
const auto result = text.nlp().pos_tags();
for (std::int64_t i = 0; i < result.tokens().numel(); ++i)
  std::cout << result.tokens().at(i) << (i + 1 < result.tokens().numel() ? " " : "\n");
```

### Output

```text
The/DT report/NN lists/VBZ plans/NNS They/PRP report/VBP plans/NNS The/DT model/NN is/VBZ training/VBG
```

## See Also

- [`lemmas`](lemmas.md) / [`stems`](stems.md): normalization that can use this tagging as context.
- [`named_entities`](named_entities.md): entity detection that can use this tagging as context.
- [TokenBatch API Reference](../../tokenbatch_api_reference.md): ownership, offsets, emptiness, and row reconstruction for ragged results.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="overlap_tokens.html"><span class="label">Previous</span><span class="title">overlap_tokens</span></a>
  <a class="next-link" href="punct_tokens.html"><span class="label">Next</span><span class="title">punct_tokens</span></a>
</div>
