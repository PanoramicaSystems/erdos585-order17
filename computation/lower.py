"""Independent dynamic program for 0/4 degrees. Python 3, standard library."""
from itertools import combinations
from functools import lru_cache
from pathlib import Path
from collections import Counter

def parse(s,n,m):
    if len(s)!=1+(n*(n-1)//2+5)//6 or s[0]!=chr(n+63) or any(not 63<=ord(x)<=126 for x in s):
        raise ValueError('format')
    b=''.join(format(ord(x)-63,'06b') for x in s[1:])
    if '1' in b[n*(n-1)//2:]:
        raise ValueError('padding')
    E={(i,j) for j in range(n) for i in range(j) if b[j*(j-1)//2+i]=='1'}
    if len(E)!=m: raise ValueError('edges')
    return E

def count(n,E):
    # Relabel by increasing degree, then settle rows of the upper triangle.
    perm=sorted(range(n),key=lambda i:sum(i in e for e in E))
    later=[[j-i-1 for j in range(i+1,n) if tuple(sorted((perm[i],perm[j]))) in E] for i in range(n)]
    @lru_cache(None)
    def ways(state):
        if not state: return 1
        d,*rem=state
        options=[j for j in later[n-len(state)] if rem[j]<4]
        ans=ways(tuple(rem)) if d==0 else 0
        for C in combinations(options,4-d):
            for j in C: rem[j]+=1
            ans+=ways(tuple(rem))
            for j in C: rem[j]-=1
        return ans
    total=ways((0,)*n)-1
    ways.cache_clear()
    return total

def check(b):
    if not b: raise ValueError('failed control')

def construction():
    B=[7,10,11,8,13,9,12]
    A=[0,3,1,6,5,2,4]
    E=[(15,16),(14,16)]
    for i,a in enumerate(A):
        E.extend([(B[i],B[(i+1)%7]),(a,B[i]),(a,B[(i+3)%7]),(a,14)])
    E.extend((i,u) for i in range(14) for u in (15,16))
    return {tuple(sorted(e)) for e in E}

if __name__=='__main__':
    for n,want in [(4,0),(5,1),(6,21)]:
        check(count(n,set(combinations(range(n),2)))==want)
    disjoint=set(combinations(range(5),2))|set(combinations(range(5,10),2))
    check(count(10,disjoint)==3)
    root=Path('input')
    for n,m,file,expect in [(17,58,'L17',1),(16,53,'L16',2),(15,48,'L15',65)]:
        rows=(root/(file+'.g6')).read_text().splitlines()
        check(len(rows)==expect)
        for s in rows:
            E=parse(s,n,m)
            if n==17:
                check(E==construction())
                print(s)
                print(' '.join('%d-%d'%e for e in sorted(E)))
                for bad in [s[:-1],s+'?',s[:-1]+'|','Q'+s[1:],'P '+s[2:]]:
                    try: parse(bad,n,m)
                    except ValueError: pass
                    else: raise ValueError('malformed input accepted')
            check(count(n,E)==0)
            if n==17: check(count(n,{(n-1-j,n-1-i) for i,j in E})==0)
        print(n,m,expect,'graphs each have zero nonempty 4-regular subgraphs')
