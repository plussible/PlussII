import json,sys,platform,datetime
nk=json.load(open(sys.argv[1]))
ice=json.load(open(sys.argv[2]))
o=[]
o.append("# NodeK and Ice speed against torch and TensorFlow\n")
o.append(f"Measured on {datetime.date.today().isoformat()} on one machine ({platform.machine()}, {platform.system()}), float32, CPU only, every library at its own default number of threads (torch {nk['threads']['torch']}). TensorFlow's GPU plugin is hidden so all three run on the CPU. These are dated measurements of that machine, not a claim about any other one, and not a statement that one library is faster than another in general.\n")
o.append("@@REF[nodek] times single NodeK calls (a module, a loss or an optimizer step) and @@REF[ice] times whole Ice training runs.\n")
o.append("## How it was measured\n")
o.append("Each row is one call of the same work in all three libraries, from the same files and the same values. The reported number is the median over 9 repetitions after two warm-up calls, in milliseconds. A layer or loss row builds the layer, loads the weights, runs the forward pass and the backward pass (the sum of the output times a fixed sensitivity). An optimizer row builds the optimizer and applies 12 update steps to two parameters (1,000,000 values each) with given gradients. Ratio is the other library's time divided by NodeK's, so a number above 1 means NodeK took less time.\n")
o.append("Reproduce with `python PlussAI/NodeK/parity/modules/module_bench.py <nodek_module_parity_runner> --json results.json` (built with `pluss build nodek_module_parity_runner`); it needs torch and TensorFlow in the Python environment.\n")
o.append("Every table here is a performance table (how long a call takes). The accuracy tables, which say whether the numbers are right, are in [NODEK_PARITY.md](NODEK_PARITY.md) and [ICE_PARITY.md](ICE_PARITY.md).\n")
o.append("## NodeK modules, losses and optimizers\n")
o.append("@@TABLE[nodek] Performance: NodeK against torch and TensorFlow, time of one forward and backward call, in milliseconds\n")
o.append("| work | build (ms) | NodeK (ms) | torch (ms) | TensorFlow (ms) | torch / NodeK | TensorFlow / NodeK |")
o.append("|---|---|---|---|---|---|---|")
for r in nk["results"]:
    n,t,f=r["nodek_ms"],r["torch_ms"],r["tf_ms"]
    o.append(f"| {r['item']} | {r.get('nodek_build_ms',0):.2f} | {n:.2f} | {t:.2f} | {f:.2f} | {t/n:.2f} | {f/n:.2f} |")
o.append("")
o.append("Reading @@REF[nodek]: a NodeK layer row builds the layer (random initial weights) and loads the given weights in every call, which torch and TensorFlow do not do inside the timed call. That construction time is measured separately, on the same call with the inputs cut to one row and no backward pass, and subtracted from the NodeK figure (the 'build' column). The linear row builds 1,000,000 random weights, about 3.7 ms. The torch and TensorFlow figures include copying the NumPy inputs in and the gradients out.\n")
o.append("What the first measurement of this report found and what changed: GELU and layer norm were built from six to a dozen element-wise operations each (a pass and an allocation per operation), and a recurrent layer selected each time step with a gather whose gradient built a full-size zero tensor per step, so the backward pass grew with the square of the sequence length. GELU, layer norm and the LSTM gate arithmetic now run as one pass each on the CPU, and a whole LSTM layer is one tape operation with its backward pass through time written out. The first measurement (construction included, a loaded machine) had GELU at 4.7 ms, layer norm at 9.1 ms, the LSTM at 53 ms and the transformer layer at 21 ms.\n")
o.append("## Ice training\n")
o.append("One whole training call on random data: a three-layer network (features, width, width, 1) with ReLU, Adam at 1e-3, mean squared error, batches in file order, no validation, no clipping. Ice runs `Outline::learn`; torch runs a hand-written loop (zero_grad, loss, backward, step); TensorFlow runs `Sequential.fit` in Keras. Median of 5 calls after one warm-up, in seconds.\n")
o.append("@@TABLE[ice] Performance: Ice against a torch loop and Keras fit, training time of a three-layer network, in seconds\n")
o.append("| rows | features | width | batch | epochs | Ice (s) | torch loop (s) | Keras fit (s) | torch / Ice | Keras / Ice |")
o.append("|---|---|---|---|---|---|---|---|---|---|")
for r in ice:
    o.append(f"| {r['rows']} | {r['features']} | {r['width']} | {r['batch']} | {r['epochs']} | {r['ice_s']:.3f} | {r['torch_s']:.3f} | {r['keras_s']:.3f} | {r['torch_s']/r['ice_s']:.2f} | {r['keras_s']/r['ice_s']:.2f} |")
o.append("")
o.append("Repeat the run before drawing a conclusion from a close row.\n")
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "parity"))
from tables import number_tables
open(sys.argv[3],"w").write(number_tables("\n".join(o)))
