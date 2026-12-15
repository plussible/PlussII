# `pluss::ai::insight::DetectionMetric` Introduction

Add the found and true objects of every picture, then call `compute`. A found box counts as right when it has the true box's class and overlaps it by at least the threshold, each true box once, best scores first; at most 100 found boxes per picture and class are looked at. Precision is read at 101 recall points, and averaged over the classes and the overlap thresholds 0.5, 0.55, ... 0.95. The scoring runs on the CPU, wherever the boxes are.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="add.html">
    <span class="label">Next</span>
    <span class="title">add</span>
  </a>
</div>
<!-- apiref:nav:end -->
