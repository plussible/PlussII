# `pluss::ai::insight::DetectionSet` Introduction

A `DetectionSet` is a `pluss::loader::Dataset` for detectors. Because pictures hold different numbers of objects, a batch cannot be a rectangle of boxes; it keeps the objects in one list and their counts, which is also how a detector's loss and [`DetectionMetric`](../../metrics/DetectionMetric.md) are fed.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="classes.html">
    <span class="label">Next</span>
    <span class="title">classes</span>
  </a>
</div>
<!-- apiref:nav:end -->
