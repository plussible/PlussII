"""Score public Series against Torch independently of optional raw SIMD trials."""
import csv
import json
from pathlib import Path
from statistics import median
import sys

groups = {
    'activations': 'relu sigmoid gelu_tanh layer_norm softmax log_softmax logsumexp'.split(),
    'arithmetic': 'add sub mul div scalar_add gt_row where_row broadcast'.split(),
    'reductions': 'sum mean var std amax amin row_std row_sum transpose_sum transpose_mean'.split(),
    'math': 'exp log sin cos tanh sqrt'.split(),
}
data, out = map(Path, sys.argv[1:])
hosts = ['ubuntu-24.04', 'ubuntu-24.04-arm', 'windows-2022']
with (out/'torch.csv').open('w', newline='') as f, (out/'highway.csv').open('w', newline='') as g:
    public = csv.writer(f)
    raw = csv.writer(g)
    public.writerow('host policy threads group op bits rows cols pluss_us torch_us numpy_us pluss_over_torch'.split())
    raw.writerow('host bits op pluss_us highway_us pluss_over_highway pluss_max_ulp highway_max_ulp'.split())
    for host in hosts:
        folder = data/host
        if not (folder/'serial.json').exists():
            continue
        for mode in ('serial', 'default'):
            report = json.loads((folder/f'{mode}.json').read_text())
            if report['failures']:
                raise ValueError((host, report['failures']))
            for group, ops in groups.items():
                ratios = []
                for c in report['cases']:
                    if c['op'] not in ops:
                        continue
                    p,t,n = (median(r[0] for r in c['times'][s]) for s in ('current','torch','numpy'))
                    ratio = p/t
                    public.writerow([host,mode,report['torch_threads'],group,c['op'],c['bits'],
                                     c['m'],c['n'],p,t,n,round(ratio,4)])
                    if c['m']*c['n'] >= 1000000:
                        ratios.append(ratio)
                if mode=='serial' and ratios:
                    print(host,group,'lower latency',sum(v<1 for v in ratios),'/',len(ratios),
                          'median ratio',round(median(ratios),3))
        trials = {}
        for path in sorted(folder.glob('highway-*.log')):
            for line in path.read_text().splitlines():
                if line.startswith('math '):
                    _,bits,name,p,t,u,v = line.split()
                    trials.setdefault((bits,name),[]).append((float(p),float(t),int(u),int(v)))
        if trials:
            ratios = []
            for key, values in trials.items():
                if len(values)!=3:
                    raise ValueError((host,key,'incomplete Highway runs'))
                a,b,u,v = zip(*values)
                ratio = median(a)/median(b)
                ratios.append(ratio)
                raw.writerow([host,*key,median(a),median(b),round(ratio,4),max(u),max(v)])
            print(host,'raw math vs Highway',sum(v<1 for v in ratios),'/',len(ratios),round(median(ratios),3))
