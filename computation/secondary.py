"""Independent small checks. Python 3.10+ standard library. Run from this directory."""
from collections import Counter
from functools import lru_cache
from itertools import combinations
from pathlib import Path

def need(ok,why):
    if not ok:
        raise ValueError(why)

def graph(row,n):
    # Interpret a graph6 record as a single binary integer.
    need(len(row)==1+(n*(n-1)+11)//12 and row[0]==63+n,"order or size")
    x=0
    for v in row[1:]:
        need(63<=v<=126,"bad digit")
        x=x*64+(v-63)
    pad=(-n*(n-1)//2)%6
    need(x%(1<<pad)==0,"bad padding")
    x>>=pad
    g=[set() for _ in range(n)]
    for j in reversed(range(n)):
        for i in reversed(range(j)):
            if x&1:
                g[i].add(j)
                g[j].add(i)
            x>>=1
    need(not x,"extra bits")
    return g

def rows(n):
    return [graph(s,n) for s in Path('input/L%d.g6'%n).read_bytes().splitlines()]

def size(g):
    return sum(map(len,g))//2

def signatures(graphs):
    # Assign vertex colours jointly. Distinct multisets certify distinct classes.
    def initial(g):
        return [(len(v),sum(len(g[i]&v) for i in v)//2) for v in g]
    colours=list(map(initial,graphs))
    for _ in range(6):
        index={}
        def label(c):
            return index.setdefault(c,len(index))
        colours=[[label((c[i],tuple(sorted(c[j] for j in v)))) for i,v in enumerate(g)]
                 for g,c in zip(graphs,colours)]
    return [tuple(sorted(c)) for c in colours]

def regular(g):
    # Every nonempty support of a 4-regular subgraph has at least five vertices.
    # For each candidate support, assign its edges to meet exact residual needs.
    # At a pivot, all positive-demand neighbours are considered, with no
    # requirement that the assigned edges be induced or connected.
    n=len(g)
    neigh=[sum(1<<i for i in v) for v in g]
    @lru_cache(None)
    def fill(deg):
        active={i for i,d in enumerate(deg) if d}
        if not active:
            return True
        i=min(active,key=lambda j: len(g[j]&active)-deg[j])
        for T in combinations(g[i]&active,deg[i]):
            d=list(deg)
            d[i]=0
            for j in T:
                d[j]-=1
            if fill(tuple(d)):
                return True
        return False
    tests=hits=0
    for mask in range(1,1<<n):
        if mask.bit_count()<5:
            continue
        t=mask
        while t:
            b=t&-t
            if (mask&neigh[b.bit_length()-1]).bit_count()<4:
                break
            t-=b
        if not t:
            tests+=1
            hits+=int(fill(tuple(4*((mask>>j)&1) for j in range(n))))
    fill.cache_clear()
    return tests,hits

def controls():
    # The complete graph on six vertices has six five-vertex supports and
    # a non-induced 4-regular graph on all six. Two K5 also admit a disconnected one.
    K5=[set(range(5))-{i} for i in range(5)]
    K6=[set(range(6))-{i} for i in range(6)]
    need(regular(K5)==(1,1) and regular(K6)==(7,7),"complete controls")
    need(regular(K5+[{j+5 for j in v} for v in K5])==(3,3),"disconnected")
    K5[0].remove(1)
    K5[1].remove(0)
    need(regular(K5)==(0,0),"missing edge")
    need(regular([set(range(2,7))]*2+[{0,1} | (set(range(2,7))-{i}) for i in range(2,7)])[1]>0,"dense control")

def structural():
    groups=Counter()
    for g in rows(14):
        m=size(g)
        need(m in (42,43,44),"14-edge slice")
        if m!=42:
            continue
        d=list(map(len,g))
        need(sum(max(0,6-x) for x in d)==10 and min(d)>=4,"deficit")
        high={i for i,x in enumerate(d) if x>=7}
        fours={i for i,x in enumerate(d) if x==4}
        linked={i for i,v in enumerate(g) if v&high}
        if fours&linked:
            groups['four-high']+=1
        else:
            must=fours|{i for i in linked if d[i]==5}
            need(len(must)>5,"unexcluded")
            groups['too-many']+=1
    print('14 vertices, 42 edges',dict(sorted(groups.items())))
    need(groups=={'four-high':6225,'too-many':2218},"partition")

def verify():
    controls()
    structural()
    for n,count,m in [(15,65,48),(16,2,53),(17,1,58)]:
        gs=rows(n)
        need(len(gs)==count and all(size(g)==m for g in gs),"dimensions")
        unique=len(set(signatures(gs)))
        need(unique==count,'signatures')
        print(n,'graphs',len(gs),'different signatures',unique)
        result=[regular(g) for g in gs]
        print(n,'supports passing minimum degree',sum(t for t,h in result),
              'supports admitting a 4-regular subgraph',sum(h for t,h in result))
        need(all(h==0 for t,h in result),"4-regular subgraph")
        if n==16:
            triangles=[]
            for g in gs:
                dg=sorted(map(len,g))
                need(dg==[5]*8+[6]*5+[7,14,15],"degree list")
                triangles.append(sorted(sum(len(g[i]&v) for i in v)//2 for v in g if len(v)==6))
                print('16 triangles through degree-six vertices',triangles[-1])
            need(sorted(triangles)==[[8,9,9,9,9],[9]*5], 'triangles')
    print("PASS listed graphs only. Completeness requires the coverage proof.")

if __name__=='__main__':
    verify()
