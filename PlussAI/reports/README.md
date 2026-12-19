# PlussAI reports

| report | question it answers |
|---|---|
| [classic against scikit-learn](CLASSIC_VS_SKLEARN.md) | Does the model and preprocessing engine give the same numbers as scikit-learn, and how fast is it? Quality and speed tables, with the bug the comparison found. |
| [lymph accuracy audit](LYMPH_REPORT.md) | Does the DataFrame interface give exactly the numbers of the engine underneath, and the numbers scikit-learn gives where it computes things itself? Test inventory, bugs found and fixed, conventions. |

Further benchmark notes live in [`../benchmarks/`](../benchmarks/README.md). Time measurements are dated, one-machine results;
quality tables can be reproduced anywhere.
