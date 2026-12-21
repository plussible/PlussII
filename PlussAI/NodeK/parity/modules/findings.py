"""The differences the parity run found, in the order they were found. Each is (where, what differed, resolution)."""

FINDINGS = [
    ("`LeakyReLU`, `Series::leaky_relu` (backward)",
     "At an input of exactly 0 the gradient was 1; torch and TensorFlow give the negative slope there (they treat 0 as non-positive).",
     "The backward pass now uses a strict `x > 0`. Covered by the \"(edge values)\" cases."),
    ("`losses::CrossEntropy` with `label_smoothing` and `class_weight`",
     "The smoothing term used the class weights divided by their sum; torch uses the weights as given and divides by the number of classes. "
     "The loss differed by about 5% for non-uniform weights and agreed only when all weights were equal.",
     "The smoothing term is now `-(sum_c w_c log p_c) / C`, as in torch. Covered by the \"label smoothing with class weights\" cases."),
    ("`optim::SGD` with `momentum` and `dampening`",
     "The momentum buffer was damped on a parameter's first step; torch starts the buffer from the gradient and damps from the second step. After 12 steps with dampening 0.3 the parameters were 20% apart.",
     "The first step of each parameter starts its buffer from the gradient (the loop, batched and fused update paths all do this). Covered by the \"momentum 0.9 dampening 0.3\" cases and by `nn_optim_test`."),
    ("`optim::Adam`, `optim::AdamW`, `optim::Minimax` with `amsgrad`",
     "The running maximum was taken over the bias-corrected second moment; the method (and torch and Keras) takes it over the uncorrected one and corrects afterwards. The two differ whenever the correction changes between steps, from the second step on (0.6% on the test problem).",
     "The maximum is taken over the uncorrected moment and then corrected. Covered by the \"amsgrad\" cases and by `nn_optim_test`."),
]
