"""Compare two room_probe CSV traces frame by frame. No tolerance for rounding."""
import csv
from itertools import groupby, zip_longest
import sys

def compare(a,b):
    left,right=csv.DictReader(a),csv.DictReader(b)
    if left.fieldnames!=right.fieldnames or not left.fieldnames:
        raise ValueError("Trace headers do not match")
    fields=left.fieldnames[3:]
    out=csv.writer(sys.stdout,lineterminator="\n")
    out.writerow(["stage","beat","different_ticks","first_tick","fields"])
    pairs=zip_longest(left,right)
    count=0
    for key,frames in groupby(pairs,lambda pair:(pair[0]["stage"],pair[0]["beat"])):
        first,changed,different=-1,set(),0
        for tick,(x,y) in enumerate(frames):
            if x is None or y is None or (y["stage"],y["beat"])!=key or x["tick"]!=y["tick"] or int(x["tick"])!=tick:
                raise ValueError("Missing or misaligned frame")
            if x!=y:
                different+=1
                if first<0:
                    first=tick
                changed.update(k for k in fields if x[k]!=y[k])
            count+=1
        if tick!=599:
            raise ValueError("Truncated 600-tick trace")
        out.writerow([*key,different,first," ".join(sorted(changed))])
    if not count:
        raise ValueError("No frames")

if __name__=="__main__":
    with open(sys.argv[1]) as a,open(sys.argv[2]) as b:
        compare(a,b)
