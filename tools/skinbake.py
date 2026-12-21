"""Hornea un personaje con huesos a una malla estatica con la pose de un clip de animacion.
   usa: huesos (transformaciones de la escena), pose (clip), malla + piel (Mesh), y los SkinnedMeshRenderer del subarbol."""
import sys,os,struct
import numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from meshdec import decode_mesh, decode_skin, rstr
from animclip import parse_clip
def qmat(q):
    x,y,z,w=q
    return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
def bake_character(root, gos, trs, go2tr, objs_by_id, scene_b, load_asset, clip=None):
    """root = GameObject raiz; trs[tid] con rot,pos,scl/scale,parent,children,go; devuelve lista de (nombre, posiciones mundo [n,3], triangulos [m,3], material PPtr)"""
    def kids(tid): return [c for c in trs[tid]['children'] if c in trs]
    # ruta de cada transform respecto de la raiz
    path_of={}; st=[(go2tr[root],'')]
    while st:
        t,pre=st.pop(); path_of[t]=pre
        for c in kids(t):
            nm=gos[trs[c]['go']]['name']; st.append((c,(pre+'/' if pre else '')+nm))
    tid_of_path={p:t for t,p in path_of.items()}
    rot_over={}
    if clip:
        miss=0
        for path,q in clip['rot'].items():
            t=tid_of_path.get(path)
            if t is None: miss+=1; continue
            rot_over[t]=q
        pos_over={tid_of_path[p]:v for p,v in clip['pos'].items() if p in tid_of_path}
    else: pos_over={}; miss=0
    wc={}
    def local(t):
        T=trs[t]; r=rot_over.get(t,T['rot']); p=pos_over.get(t,T['pos']); s=T.get('scale',T.get('scl'))
        M=np.eye(4); M[:3,:3]=qmat(r)*np.array(s)[None,:]; M[:3,3]=p; return M
    def world(t):
        if t in wc: return wc[t]
        M=local(t)
        pt=trs[t]['parent']
        if pt in trs: M=world(pt)@M
        wc[t]=M; return M
    out=[]
    sub=[go2tr[root]]; seen=[]
    while sub:
        t=sub.pop(); seen.append(t); sub+=kids(t)
    for t in seen:
        g=trs[t]['go']
        for c,f,pid in gos[g]['comps']:
            if c!=137: continue
            o=objs_by_id[pid]; p=o[1]
            nmat=struct.unpack_from('<I',scene_b,p+0x1c)[0]
            mats=[struct.unpack_from('<ii',scene_b,p+0x20+8*i) for i in range(nmat)]
            mq=p+0x20+8*nmat+0x20
            mfid,mpid=struct.unpack_from('<ii',scene_b,mq)
            nbn=struct.unpack_from('<I',scene_b,mq+8)[0]
            bones=[struct.unpack_from('<ii',scene_b,mq+12+8*i)[1] for i in range(nbn)]
            mb,mo,msz,mfile=load_asset(mfid,mpid)
            m=decode_mesh(mb,mo,msz); sk=decode_skin(mb,mo,msz)
            if m is None or sk is None or len(sk[0])!=len(bones): continue
            bind,w,bi=sk
            BM=np.array([world(bt)@bind[i] for i,bt in enumerate(bones)])
            V=np.hstack([m['pos'],np.ones((m['vc'],1))]); P=np.zeros((m['vc'],3))
            for k in range(4): P+=w[:,k:k+1]*np.einsum('nij,nj->ni',BM[bi[:,k]],V)[:,:3]
            subs=[(tr_,mats[min(si,len(mats)-1)]) for si,tr_ in enumerate(m['sub_tris'])]
            out.append(dict(name=gos[g]['name'],pos=P,uv0=m.get('uv0'),subs=subs,vc=m['vc']))
    return out,miss
