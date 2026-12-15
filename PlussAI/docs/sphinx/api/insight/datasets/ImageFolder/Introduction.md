# `pluss::ai::insight::ImageFolder` Introduction

An `ImageFolder` is a `pluss::loader::Dataset`: hand it to a `pluss::loader::DataLoader` and it gives batches of pictures with their class numbers. The pictures of a batch must share a size; if the files differ, resize them in `ImageFolderOptions::transform`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="classes.html">
    <span class="label">Next</span>
    <span class="title">classes</span>
  </a>
</div>
<!-- apiref:nav:end -->
