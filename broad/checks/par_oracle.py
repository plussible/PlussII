import os
import numpy as np, pandas as pd
from scipy.stats import norm
S,K,r,v,T=100,105,0.03,0.2,1.0
d1=(np.log(S/K)+(r+.5*v*v)*T)/(v*np.sqrt(T)); d2=d1-v*np.sqrt(T)
print("exact", S*norm.cdf(d1)-K*np.exp(-r*T)*norm.cdf(d2))
d=pd.read_csv(os.path.join(os.environ["BROAD_DATA"], "options.csv"))
sl=[]
for _,g in d[d.isCall==0].groupby("Date"):
    x,y=g.Strike.values,g.ImpliedVol.values
    sl.append(np.polyfit(x,y,1)[0] if x.var()>0 else 0.0)
print("days with puts",len(sl),"mean slope (days with puts only)",np.mean(sl))
