import os
import pandas as pd
d = pd.read_csv(os.path.join(os.environ["BROAD_DATA"], "housing.csv"))
print("rows", len(d), "features", d.shape[1])
print("bedroom nulls", d.total_bedrooms.isna().sum())
d["rooms_per_household"] = d.total_rooms / d.households
g = d.groupby("ocean_proximity").median_house_value.agg(["count", "mean", "std", "max"])
print(g)
print("mean rooms_per_household", d.rooms_per_household.mean())
print("corr value~income", d.median_house_value.corr(d.median_income))
print(d.describe().T[["mean","std","min","max"]])
