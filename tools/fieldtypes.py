import sys,os,struct,re
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from ildis import Asm
_cache={}
def load_fields(U):
    """campos (nombre, tipo, banderas) de cada clase de Assembly-UnityScript.dll"""
    if U in _cache: return _cache[U]
    a=Asm(U+'Assembly-UnityScript.dll')
    _cache[U]=_extract(a); return _cache[U]

def cint(b,p):
    c=b[p]
    if c&0x80==0: return c,p+1
    if c&0xC0==0x80: return ((c&0x3f)<<8)|b[p+1],p+2
    return ((c&0x1f)<<24)|(b[p+1]<<16)|(b[p+2]<<8)|b[p+3],p+4
def blob(a,i):
    p=a.blob+i; n,p=cint(a.d,p); return a.d[p:p+n]
def typ(a,b,p):
    t=b[p]; p+=1
    prim={2:'bool',3:'char',4:'sbyte',5:'byte',6:'short',7:'ushort',8:'int',9:'uint',10:'long',11:'ulong',12:'float',13:'double',14:'string',28:'object'}
    if t in prim: return prim[t],p
    if t in (0x11,0x12):
        v,p=cint(b,p); tag=v&3; ix=v>>2; tb={0:2,1:1}.get(tag)
        return (('struct ' if t==0x11 else '')+(a.tname(tb,ix) if tb else '?')),p
    if t==0x1d:
        s,p=typ(a,b,p); return s+'[]',p
    return 't%02x'%t,p
def _extract(a):
  tds=a.tabs[2]; fds=a.tabs[4]
  out={}
  for i,td in enumerate(tds):
      name=a.tname(2,i+1)
      fs=td[4]; fe=tds[i+1][4] if i+1<len(tds) else len(fds)+1
      fl=[]
      for f in range(fs,fe):
          fl_flags=fds[f-1][0]; nm=a.S(fds[f-1][1]); sig=blob(a,fds[f-1][2]); t,_=typ(a,sig,1)
          fl.append((nm,t,fl_flags))
      out[name]=fl

  return out
