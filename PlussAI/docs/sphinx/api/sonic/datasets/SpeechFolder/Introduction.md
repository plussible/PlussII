# `pluss::ai::sonic::SpeechFolder` Introduction

`SpeechFolder` is a `pluss::loader::Dataset` for training a speech recogniser. Each sample has four fields: the clip `[1, 1, samples]`, the class numbers of the transcript `[1, longest]` padded with 0, the clip's own length in samples `[1]` and the transcript's length `[1]`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="files.html">
    <span class="label">Next</span>
    <span class="title">files</span>
  </a>
</div>
<!-- apiref:nav:end -->
