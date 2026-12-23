"""Fault injection for the independent checker, using only temporary copies."""
import os,sys,subprocess,tempfile,resource
from pathlib import Path
def test(binary,n):
    exe=Path(binary).resolve()
    resource.setrlimit(resource.RLIMIT_CORE,(0,0))
    def run(expect,reason=None):
        result=subprocess.run([exe,str(n),str(n)],cwd=tmp,capture_output=True,env=dict(os.environ,OMP_NUM_THREADS='1',LC_ALL='C'))
        if (result.returncode==0)!=expect or (reason and reason not in result.stderr):
            raise ValueError((expect,reason,result.returncode,result.stderr[-500:]))
    with tempfile.TemporaryDirectory() as tmp:
        for k in (n-1,n):
            source=Path('L%d.g6'%k)
            tmpfile=Path(tmp)/source.name
            tmpfile.write_bytes(source.read_bytes())
        rows=tmpfile.read_bytes().splitlines(keepends=True)
        run(True)
        tmpfile.write_bytes(b''.join(rows[1:]))
        run(False,b'Uncovered order')
        print('PASS missing row rejected at order',n)
        if n==16:
            tmpfile.write_bytes(b''.join(rows[:-1]))
            run(False,b'Uncovered order')
            print('PASS missing last row rejected at order',n)
        tmpfile.write_bytes(b''.join(rows+[rows[0]]))
        run(False,b'duplicate class')
        print('PASS duplicate row rejected at order',n)
        tmpfile.write_bytes(b'!'+b''.join(rows)[1:])
        run(False,b'incorrect row')
        print('PASS wrong header rejected at order',n)
        tmpfile.write_bytes(b''.join(rows)[:-1])
        run(False,b'file size')
        print('PASS truncated file rejected at order',n)
        # Reverse vertex labels of every candidate and reverse the file.
        def reverse(row):
            raw=''.join(f'{v-63:06b}' for v in row[1:-1])
            def val(i,j):
                a,b=n-1-j,n-1-i
                return raw[b*(b-1)//2+a]
            out=''.join(val(i,j) for j in range(n) for i in range(j))
            out+='0'*(-len(out)%6)
            return row[:1]+bytes(int(out[t:t+6],2)+63 for t in range(0,len(out),6))+b'\n'
        tmpfile.write_bytes(b''.join(map(reverse,reversed(rows))))
        run(True)
        print('PASS permuted catalogue at order',n)
if __name__=='__main__':
    test(sys.argv[1],8)
    if len(sys.argv)>2:test(sys.argv[1],16)
