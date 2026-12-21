#!/usr/bin/env python
"""Compare NodeK modules, losses and optimizers with torch and TensorFlow, value for value and gradient for gradient.

    python module_parity.py <build directory>/.../nodek_module_parity_runner [--json out.json]

Run it with an interpreter that has torch, TensorFlow and numpy (the nlp_env environment). Exit code 0 means every case
agreed.
"""

import sys

import cases_activation
import cases_layer
import cases_loss
import cases_rnn
import cases_attention
import cases_optim
from framework import main

if __name__ == "__main__":
    sys.exit(main([cases_activation.build, cases_loss.build, cases_layer.build, cases_rnn.build, cases_attention.build, cases_optim.build], __doc__))
