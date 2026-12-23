"""Prove deletion closure of the specified envelopes by integer inequalities."""
from collections import defaultdict
from math import comb
cut=[0,0,1,2,4,6,8,11,14,18,22,26,31,36,41,47,53,59]
# Lower bound on minimum degree, upper bound on number of fours, upper
# bound on sum of positive shortfalls below degree six.
inf=200
special={(9,18):(3,inf,inf), (10,22):(3,inf,inf), (11,26):(4,inf,inf),
         (12,31):(4,5,14), (13,36):(4,5,10), (13,37):(4,inf,14),
         (14,41):(5,inf,6), (14,42):(4,inf,10), (15,47):(5,inf,6)}
def verify():
    back=defaultdict(list)
    for n in range(2,18):
        for m in range(cut[n],comb(n,2)+1):
            required,_,budget=special.get((n,m),(0,inf,inf))
            for k in range(required,2*m//n+1):
                p=(n-1,m-k)
                if p[1]<cut[n-1]:
                    raise ValueError(('cut',p,n,m,k))
                if p not in special: continue
                low,fours,deficit=special[p]
                # Every remaining vertex loses at most one incident edge.
                lower=max(0,k-1)
                fmax=0 if k>=6 else k if k==5 else n-1
                dmax=min(n*max(0,6-k),budget)-max(0,6-k)+k
                if lower<low or fmax>fours or dmax>deficit:
                    raise ValueError(('profile',p,n,m,k,lower,fmax,dmax))
                back[p].append((m,k))
    for p in special:
        print(p,'can arise from (edges, minimum degree)',back[p])
    print('PASS deletion closure including all sizes above threshold')
if __name__=='__main__':verify()
