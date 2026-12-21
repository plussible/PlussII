"""The differences the parity run found, in the order they were found. Each is (where, what differed, resolution)."""

FINDINGS = [
    ("`LeakyReLU`, `Series::leaky_relu` (backward)",
     "At an input of exactly 0 the gradient was 1; torch and TensorFlow give the negative slope there (they treat 0 as non-positive).",
     "The backward pass now uses a strict `x > 0`. Covered by the \"(edge values)\" cases."),
    ("`losses::CrossEntropy` with `label_smoothing` and `class_weight`",
     "The smoothing term used the class weights divided by their sum; torch uses the weights as given and divides by the number of classes. "
     "The loss differed by about 5% for non-uniform weights and agreed only when all weights were equal.",
     "The smoothing term is now `-(sum_c w_c log p_c) / C`, as in torch. Covered by the \"label smoothing with class weights\" cases."),
]
