#!/usr/bin/env python3
"""Convierte una escena de Unity 3.5 (level1, level2...) a un blob binario para PS2.
Uso: python convert_scene.py <uploads_dir> <level> <out_dir>
Formato PZW1 (little endian):
  header: magic 'PZW1', nTex, nBatch, nVerts, nIdx, posScale(float)
  tex[nTex]: w(u16) h(u16) dataOffset(u32)  -> datos: 1024B paleta RGBA + w*h indices (CLUT8)
  batch[nBatch] (24B): texId(i16, -1=sin textura) pad(u16) firstVert vertCount firstIdx idxCount (u32) colorRGBA(u32: R|G<<8|B<<16|0x80<<24, formato GS)
  verts: x,y,z (i16, * posScale = metros), u,v (i16, 8.8 fijo)
  idx: u16 (triangle list, relativos a firstVert)
"""
import sys,struct,os,json
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
from unity9 import parse
from meshdec import decode_mesh, rstr
from texdec import decode_texture
U,LEVEL,OUT=sys.argv[1].rstrip('/')+'/',sys.argv[2],sys.argv[3]
MAXTEX=int(os.environ.get('MAXTEX','128'))
files={}
def F(n):
    if n not in files: files[n]=dict(objs=[],ext=[],b=b'') if 'default' in n else parse(U+n)   # 'library/unity default resources' no es un archivo: solo primitivas integradas
    return files[n]
def resolve(fname,fid,pid):
    if pid==0: return None
    if fid==0: return (fname,pid)
    ext=F(fname)['ext'][fid-1]
    if 'default' in ext: return (ext,pid)
    if not ext.endswith('.assets') and ext not in ('mainData',) and not ext.startswith('level'): return None
    return (ext,pid)
def objs_by_class(fname,cls): return [o for o in F(fname)['objs'] if o[3]==cls]
def find(fname,pid):
    for o in F(fname)['objs']:
        if o[0]==pid: return o
# ---- materials -> main texture
def material_info(key):
    """devuelve (texkey|None, (r,g,b)) ; color por defecto gris claro si es material por defecto de Unity"""
    if key is None: return None,(200,200,200),1.0
    fname,pid=key; d=F(fname); o=find(fname,pid)
    if o is None or o[3]!=21: return None,(200,200,200),1.0
    b=d['b']; p=o[1]; n,p=rstr(b,p); p+=8
    nt=struct.unpack_from('<I',b,p)[0]; p+=4; tex=None
    for i in range(nt):
        nm,p=rstr(b,p); fid,tp=struct.unpack_from('<ii',b,p); p+=8+16
        if nm=='_MainTex': tex=resolve(fname,fid,tp)
    nf=struct.unpack_from('<I',b,p)[0]; p+=4
    for i in range(nf):
        nm,p=rstr(b,p); p+=4
    nc=struct.unpack_from('<I',b,p)[0]; p+=4; col=(255,255,255); alpha=1.0
    for i in range(nc):
        nm,p=rstr(b,p); c=struct.unpack_from('<4f',b,p); p+=16
        if nm=='_Color': col=tuple(int(max(0,min(1,x))*255) for x in c[:3]); alpha=c[3]
    return tex,col,alpha
tex_cache={}
def tex_info(key):
    if key is None: return None
    if key in tex_cache: return tex_cache[key]
    fname,pid=key; o=find(fname,pid)
    if o is None or o[3]!=28: tex_cache[key]=None; return None
    name,img,fmt=decode_texture(F(fname)['b'],o[1],o[2])
    if img is None: tex_cache[key]=None; return None
    w,h=img.size; s=max(1,max(w,h)//MAXTEX)
    nw,nh=max(8,w//s),max(8,h//s)
    small=img.convert('RGB').resize((nw,nh),Image.LANCZOS)
    q=small.quantize(256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
    pal=np.array(q.getpalette()[:768],np.uint8).reshape(-1,3)
    pal=np.vstack([pal,np.zeros((256-len(pal),3),np.uint8)])
    avg=np.array(small).reshape(-1,3).mean(0)
    tex_cache[key]=dict(name=name,w=nw,h=nh,pal=pal,idx=np.array(q,np.uint8),avg=avg)
    return tex_cache[key]
# ---- scene
sc=F(LEVEL); b=sc['b']; ext=sc['ext']
def qmul(a,b_):
    x1,y1,z1,w1=a; x2,y2,z2,w2=b_
    return (w1*x2+x1*w2+y1*z2-z1*y2, w1*y2-x1*z2+y1*w2+z1*x2, w1*z2+x1*y2-y1*x2+z1*w2, w1*w2-x1*x2-y1*y2-z1*z2)
def qmat(q):
    x,y,z,w=q
    return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
trs={}
for o in sc['objs']:
    if o[3]==4:
        p=o[1]; go=struct.unpack_from('<ii',b,p); p+=8
        rot=struct.unpack_from('<4f',b,p);p+=16; pos=struct.unpack_from('<3f',b,p);p+=12; scl=struct.unpack_from('<3f',b,p);p+=12
        n=struct.unpack_from('<I',b,p)[0];p+=4
        ch=[struct.unpack_from('<ii',b,p+8*i)[1] for i in range(n)]; p+=8*n
        fa=struct.unpack_from('<ii',b,p)
        trs[o[0]]=dict(rot=rot,pos=pos,scl=scl,parent=fa[1],go=go[1],children=ch)
wcache={}
def world(tid):
    if tid in wcache: return wcache[tid]
    t=trs[tid]; M=np.eye(4)
    R=qmat(t['rot'])*np.array(t['scl'])[None,:]
    M[:3,:3]=R; M[:3,3]=t['pos']
    if t['parent'] in trs: M=world(t['parent'])@M
    wcache[tid]=M; return M
gos={}
for o in sc['objs']:
    if o[3]==1:
        p=o[1]; n=struct.unpack_from('<I',b,p)[0]; p+=4
        comps=[struct.unpack_from('<iii',b,p+12*i) for i in range(n)]; p+=12*n+4
        name,p=rstr(b,p); tag=struct.unpack_from('<H',b,p)[0]; act=b[p+2]
        gos[o[0]]=dict(name=name,comps=comps,active=act)
go2tr={t['go']:tid for tid,t in trs.items()}
def parent_go(go):
    t=go2tr.get(go)
    if t is None: return None
    pt=trs[t]['parent']; return trs[pt]['go'] if pt in trs else None
def eff_active(go):
    """un objeto esta realmente activo solo si el y TODOS sus padres lo estan"""
    while go is not None:
        if not gos[go]['active']: return False
        go=parent_go(go)
    return True
def subtree(go):
    res=[go]; st=[go2tr[go]] if go in go2tr else []
    while st:
        t=st.pop()
        for c in trs[t]['children']:
            if c in trs: res.append(trs[c]['go']); st.append(c)
    return res
def camera_ancestor(go):
    """si 'go' cuelga del jugador (objeto con CharacterController) devuelve el GameObject de su camara; si no, None"""
    g=parent_go(go); player=None
    while g is not None:
        if any(c[0]==143 for c in gos[g]['comps']): player=g; break
        g=parent_go(g)
    if player is None: return None
    for x in subtree(player):
        if any(c[0]==20 for c in gos[x]['comps']): return x
    return None
import story_objects
roots=story_objects.object_roots(U,LEVEL)
GROUPS=[]            # indice+1 = id de grupo
group_of={}          # GameObject -> id de grupo
obj_group={}         # nombre de objeto de historia -> id de grupo
for name in story_objects.OBJ_ORDER:
    r=roots.get(name)
    if r is None: continue
    if r not in [g['root'] for g in GROUPS]:
        cam=camera_ancestor(r)
        GROUPS.append(dict(root=r,name=gos[r]['name'],on=1 if eff_active(r) else 0,viewmodel=cam is not None,cam=cam))
    gid_=[g['root'] for g in GROUPS].index(r)+1
    obj_group[name]=gid_
for i,g in enumerate(GROUPS):
    for x in subtree(g['root']): group_of.setdefault(x,i+1)
if GROUPS: print('grupos de objetos de la historia:',[(i+1,g['name'],'ON' if g['on'] else 'off','en la mano' if g['viewmodel'] else '') for i,g in enumerate(GROUPS)])
from animclip import parse_clip

# ---- puerta principal: la hoja ('door2_dxf1/Mesh1') gira sobre su eje vertical; DoorOpen/DoorClose dan los angulos por clave
DOOR=None
doorgo=[g for g,gg in gos.items() if gg['name']=='MainDoor' and any(x[0]==111 for x in gg['comps'])]
if doorgo:
    clips={}
    for fn in ('sharedassets2.assets','sharedassets3.assets','sharedassets0.assets','sharedassets1.assets'):
        try: dd=F(fn)
        except Exception: continue
        for o in dd['objs']:
            if o[3]==74:
                nm=rstr(dd['b'],o[1])[0]
                if nm in('DoorOpen','DoorClose'): clips[nm]=parse_clip(dd['b'],o[1],o[2])
    if len(clips)==2:
        path=list(clips['DoorOpen']['rotkeys'].keys())[0]
        node=doorgo[0]
        for part in path.split('/'):
            nxt=[trs[ch]['go'] for ch in trs[go2tr[node]]['children'] if ch in trs and gos[trs[ch]['go']]['name']==part]
            node=nxt[0] if nxt else None
            if node is None: break
        if node is not None:
            th=lambda K: 2*np.arctan2(K[:,2],K[:,4])        # angulo de giro alrededor de Y de la clave (x,y,z,w) = columnas 1..4
            ko,kc=clips['DoorOpen']['rotkeys'][path],clips['DoorClose']['rotkeys'][path]
            th0=th(ko)[0]
            Mw=world(go2tr[node]); DOOR=dict(node=node,pivot=(float(Mw[0,3]),float(Mw[2,3])),
                open=[(float(k[0]),float(t-th0)) for k,t in zip(ko,th(ko))],close=[(float(k[0]),float(t-th0)) for k,t in zip(kc,th(kc))])
            # el nodo animado (con sus hijos) es un grupo mas (inicialmente visible)
            if node not in [g['root'] for g in GROUPS]:
                GROUPS.append(dict(root=node,name=gos[node]['name'],on=1 if eff_active(node) else 0,viewmodel=False,cam=None))
                for x in subtree(node): group_of.setdefault(x,len(GROUPS))
            DOOR['group']=[g['root'] for g in GROUPS].index(node)+1
            obj_group['MAIN_DOOR']=DOOR['group']
            print('puerta:',path,'| pivote',[round(v,2) for v in DOOR['pivot']],'| abre',[(round(t,2),round(a,2)) for t,a in DOOR['open']])

mesh_cache={}
def builtin_mesh(pid):
    """primitivas integradas de Unity (library/unity default resources): Plane 10209 (10x10 en XZ, mira hacia arriba), Cube 10202 (1x1x1)"""
    if pid==10209:
        P=np.array([[-5,0,-5],[5,0,-5],[-5,0,5],[5,0,5]],float); T=np.array([[0,2,3],[0,3,1]])
    elif pid==10202:
        P=np.array([[x,y,z] for x in(-.5,.5) for y in(-.5,.5) for z in(-.5,.5)],float)
        faces=[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]
        T=[]
        for q in faces:
            for tri in ((q[0],q[1],q[2]),(q[0],q[2],q[3])):
                a,b_,c=P[list(tri)]; n=np.cross(b_-a,c-a)
                T.append(tri if np.dot(n,(a+b_+c)/3)>0 else (tri[0],tri[2],tri[1]))   # normal saliente = cross(b-a,c-a)
        T=np.array(T)
    else: return None
    return dict(name='builtin%d'%pid,pos=P,uv0=np.zeros((len(P),2)),vc=len(P),sub_tris=[T],tris=T,subs=[])
def get_mesh(key):
    if key in mesh_cache: return mesh_cache[key]
    fname,pid=key
    if 'default' in fname: m=builtin_mesh(pid)
    else:
        o=find(fname,pid)
        m=decode_mesh(F(fname)['b'],o[1],o[2]) if o and o[3]==43 else None
    mesh_cache[key]=m; return m
tex_ids={}; tex_list=[]
def tex_id(info_key):
    if info_key is None: return -1
    if info_key in tex_ids: return tex_ids[info_key]
    ti=tex_info(info_key)
    if ti is None: tex_ids[info_key]=-1; return -1
    tex_ids[info_key]=len(tex_list); tex_list.append(ti); return tex_ids[info_key]

# ---- simplificacion por agrupacion de vertices (clustering): los props chicos traen decenas de miles de triangulos
def decimate(P,UV,T,cap):
    """reduce el submesh a <= cap triangulos agrupando vertices en celdas (busqueda binaria del tamano de celda)"""
    if len(T)<=cap: return P,UV,T
    mn=P.min(0); diag=float(np.linalg.norm(P.max(0)-mn))+1e-9
    lo,hi=diag/1024.0,diag; best=None; last=None
    for _ in range(16):
        c=np.sqrt(lo*hi)
        key=np.floor((P-mn)/c).astype(np.int64)
        uniq,inv=np.unique(key,axis=0,return_inverse=True); inv=inv.reshape(-1)
        cnt=np.bincount(inv).astype(np.float64)
        nP=np.stack([np.bincount(inv,P[:,d])/cnt for d in range(3)],1)
        nUV=np.stack([np.bincount(inv,UV[:,d])/cnt for d in range(2)],1)
        T2=inv[T]; keep=(T2[:,0]!=T2[:,1])&(T2[:,1]!=T2[:,2])&(T2[:,0]!=T2[:,2]); T2=T2[keep]
        if len(T2):
            srt=np.sort(T2,axis=1); _,ui=np.unique(srt,axis=0,return_index=True); T2=T2[np.sort(ui)]
        last=(nP,nUV,T2)
        if len(T2)<=cap: best=last; hi=c
        else: lo=c
    res=best if best is not None else last
    # quitar vertices sin usar
    used=np.unique(res[2]); rm=np.full(len(res[0]),-1,np.int64); rm[used]=np.arange(len(used))
    return res[0][used],res[1][used],rm[res[2]]
DEC_STATS=dict(before=0,after=0,batches=0)
gbbox={}   # grupo -> [min xyz, max xyz]
verts=[];idxs=[];batches=[]
skipped=dict(inactive=0,skinned=0,nomesh=0)
vbase=0;ibase=0
allpos=[]
for gid,g in gos.items():
    cls={c:(f,p) for c,f,p in g['comps']}
    if 33 not in cls or 23 not in cls or 4 not in cls: continue
    grp=group_of.get(gid,0)
    if grp==0 and not eff_active(gid): skipped['inactive']+=1; continue
    mf=find(LEVEL,cls[33][1]); mr=find(LEVEL,cls[23][1])
    if not b[mr[1]+8]: skipped['renderer desactivado']=skipped.get('renderer desactivado',0)+1; continue   # MeshRenderer.enabled = falso: cajas invisibles (bloqueos, triggers) y la capsula del jugador
    mkey=resolve(LEVEL,*struct.unpack_from('<ii',b,mf[1]+8))
    m=get_mesh(mkey) if mkey else None
    if m is None: skipped['nomesh']+=1; continue
    # materials
    p=mr[1]+8+4+16; nm=struct.unpack_from('<I',b,p)[0]; p+=4
    mats=[resolve(LEVEL,*struct.unpack_from('<ii',b,p+8*i)) for i in range(nm)]
    W=world(cls[4][1])
    padbits=grp<<8
    if grp and GROUPS[grp-1]['viewmodel']:     # pegado a la camara: se guarda en coordenadas de camara
        W=np.linalg.inv(world(go2tr[GROUPS[grp-1]['cam']]))@W; padbits|=2
    P=np.hstack([m['pos'],np.ones((m['vc'],1))])@W.T
    P=P[:,:3]; UV=m['uv0'] if 'uv0' in m else np.zeros((m['vc'],2))
    for si,t in enumerate(m['sub_tris']):
        if len(t)==0: continue
        used=np.unique(t); remap=np.zeros(m['vc'],np.int64); remap[used]=np.arange(len(used))
        tk,col,alpha=material_info(mats[min(si,len(mats)-1)]) if mats else (None,(200,200,200),1.0)
        if alpha<0.05: skipped['material transparente']=skipped.get('material transparente',0)+1; continue   # p.ej. el 'Fader' de los fundidos
        tid=tex_id(tk)
        sv=P[used]; suv=UV[used]; tl=remap[t]
        rr=float(np.linalg.norm(sv.max(0)-sv.min(0)))/2
        if rr<4.0 and len(tl)>60+400*rr and os.environ.get('NODECIMATE')!='1':
            DEC_STATS['before']+=len(tl); sv,suv,tl=decimate(sv,suv,tl,int(60+400*rr)); DEC_STATS['after']+=len(tl); DEC_STATS['batches']+=1
        used=np.arange(len(sv))
        if grp:
            bb=gbbox.setdefault(grp,[sv.min(0),sv.max(0)]); bb[0]=np.minimum(bb[0],sv.min(0)); bb[1]=np.maximum(bb[1],sv.max(0))
        verts.append((sv,suv)); allpos.append(sv)
        ii=tl.reshape(-1).astype(np.uint16)
        idxs.append(ii)
        batches.append((tid,vbase,len(used),ibase,len(ii),col[0]|col[1]<<8|col[2]<<16|0x80<<24,padbits))
        vbase+=len(used); ibase+=len(ii)

# ---- personajes con huesos (el cuerpo de Mia y el del hombre): se hornean a malla fija con la pose de su clip
from skinbake import bake_character
from animclip import parse_clip
objs_by_id={o[0]:o for o in sc['objs']}
def load_asset(fid,pid):
    fn=ext[fid-1] if fid else LEVEL; dd=F(fn); o=find(fn,pid); return dd['b'],o[1],o[2],fn
CHAR_CAP=[('body',1600),('hair',200),('eyes',60),('teeth',40)]     # tope de triangulos por parte (la PS2 no soporta 13.000 por personaje)
char_stats=[]
done_roots=set()
for gi,gr in enumerate(GROUPS):
    root=gr['root']
    if root in done_roots: continue
    done_roots.add(root)
    if not any(c[0]==137 for x in subtree(root) for c in gos[x]['comps']): continue
    clip=None
    ac=[c for c in gos[root]['comps'] if c[0]==111]
    if ac:      # Animation.m_Animation = clip por defecto (la pose)
        ao=objs_by_id[ac[0][2]]; cf,cp=struct.unpack_from('<ii',b,ao[1]+12)
        cfile=ext[cf-1] if cf else LEVEL; co=find(cfile,cp)
        if co is not None and co[3]==74: clip=parse_clip(F(cfile)['b'],co[1],co[2])
    parts,miss=bake_character(root,gos,trs,go2tr,objs_by_id,b,load_asset,clip)
    grp=gi+1; nb_before=ibase
    for part in parts:
        cap=1800
        for key,cv in CHAR_CAP:
            if key in part['name'].lower(): cap=cv; break
        total_tris=sum(len(T) for T,_m in part['subs'])
        for T,mref in part['subs']:
            if len(T)==0: continue
            used=np.unique(T); remap=np.zeros(part['vc'],np.int64); remap[used]=np.arange(len(used))
            sv=part['pos'][used]; suv=part['uv0'][used] if part['uv0'] is not None else np.zeros((len(used),2)); tl=remap[T]
            share=max(1,int(cap*len(T)/max(1,total_tris)))
            if len(tl)>share: sv,suv,tl=decimate(sv,suv,tl,share)
            tk,col,alpha=material_info(resolve(LEVEL,*mref))
            if alpha<0.05: continue
            tid=tex_id(tk)
            bb=gbbox.setdefault(grp,[sv.min(0),sv.max(0)]); bb[0]=np.minimum(bb[0],sv.min(0)); bb[1]=np.maximum(bb[1],sv.max(0))
            verts.append((sv,suv)); allpos.append(sv)
            ii=tl.reshape(-1).astype(np.uint16); idxs.append(ii)
            batches.append((tid,vbase,len(sv),ibase,len(ii),col[0]|col[1]<<8|col[2]<<16|0x80<<24,grp<<8))
            vbase+=len(sv); ibase+=len(ii)
    char_stats.append((gr['name'],(ibase-nb_before)//3,miss))
if char_stats: print('personajes horneados (nombre, triangulos finales, curvas sin hueso):',char_stats)
# ---- terreno de Unity -> baldosas (cada una es un lote: recorte y cribado por distancia funcionan bien)
from terrain import load_terrain
def avg_color_by_name(sub,default):
    for fn in ('sharedassets2.assets','sharedassets3.assets','sharedassets0.assets','sharedassets1.assets'):
        try: dd=F(fn)
        except Exception: continue
        for o in dd['objs']:
            if o[3]==28:
                nm=rstr(dd['b'],o[1])[0]
                if sub in nm.lower():
                    n_,img,_f=decode_texture(dd['b'],o[1],o[2])
                    if img is not None: return tuple(int(x) for x in np.array(img.convert('RGB').resize((16,16))).reshape(-1,3).mean(0))
    return default
TERR=load_terrain(U,LEVEL) if os.environ.get('NOTERRAIN')!='1' else None
terr_info=None
if TERR is not None:
    TH=TERR['H']+TERR['base_y']; res=TH.shape[0]
    tw=TERR['dx']*(res-1); td=TERR['dz']*(res-1)
    flat=(TH.max()-TH.min())<0.01; T=10.0 if flat else 5.0
    ntx=int(round(tw/T)); ntz=int(round(td/T))
    def hs(ix,iz):   # altura en el nodo (ix,iz) de la malla de baldosas (muestreo del mapa de alturas)
        u=min(res-1,max(0,int(round(ix*(res-1)/ntx)))); v=min(res-1,max(0,int(round(iz*(res-1)/ntz)))); return TH[v,u]
    gc=avg_color_by_name('grass',(70,100,50)); cc_=avg_color_by_name('cliff',(95,85,75))
    colg=gc[0]|gc[1]<<8|gc[2]<<16|0x80<<24; colc=cc_[0]|cc_[1]<<8|cc_[2]<<16|0x80<<24
    nt=0
    for iz in range(ntz):
        for ix in range(ntx):
            h00,h10,h01,h11=hs(ix,iz),hs(ix+1,iz),hs(ix,iz+1),hs(ix+1,iz+1)
            x0=TERR['x0']+ix*T; z0=TERR['z0']+iz*T
            P4=np.array([[x0,h00,z0],[x0+T,h10,z0],[x0,h01,z0+T],[x0+T,h11,z0+T]])
            slope=max(abs(h10-h00),abs(h11-h01),abs(h01-h00),abs(h11-h10))/T
            ii=np.array([0,2,3, 0,3,1],np.uint16)
            verts.append((P4,np.zeros((4,2)))); allpos.append(P4); idxs.append(ii)
            batches.append((-1,vbase,4,ibase,6,colc if slope>0.7 else colg,0)); vbase+=4; ibase+=6; nt+=1
    terr_info=dict(tiles=nt,tile_m=T,flat=bool(flat),grass=gc,cliff=cc_)
    print('terreno:',terr_info)
V=np.vstack([v[0] for v in verts]); UV=np.vstack([v[1] for v in verts])
lo,hi=V.min(0),V.max(0)
scale=max(abs(lo).max(),abs(hi).max())/32000.0
pos16=np.round(V/scale).astype('<i2'); uv16=np.clip(np.round(UV*256),-32768,32767).astype('<i2')
vb=np.hstack([pos16,uv16]).astype('<i2').tobytes()
ib=np.concatenate(idxs).astype('<u2').tobytes()
# textures blob
tb=b''; toff=[]
for t in tex_list:
    toff.append(len(tb)); rgba=np.hstack([t['pal'],np.full((256,1),128,np.uint8)]).tobytes()  # alpha 0x80 = opaco en GS
    tb+=rgba+t['idx'].tobytes()
head=struct.pack('<4sIIIIf',b'PZW1',len(tex_list),len(batches),len(V),len(ib)//2,scale)
tt=b''.join(struct.pack('<HHI',t['w'],t['h'],o) for t,o in zip(tex_list,toff))
bt=b''.join(struct.pack('<hHIIIII',tid,pd,fv,vc,fi,ic,cc) for tid,fv,vc,fi,ic,cc,pd in batches)
os.makedirs(OUT,exist_ok=True)
blob=head+tt+bt+vb+ib+tb
open(os.path.join(OUT,LEVEL+'_world.bin'),'wb').write(blob)
tris=len(ib)//6

# ---- tabla de objetos de la historia para el motor (levelN_objects.h)
P_=LEVEL.upper()
ng=len(GROUPS)
lines=['/* AUTOGENERADO por tools/convert_scene.py (%s). Objetos de la historia = grupos de mallas que se encienden/apagan. */'%LEVEL,
       '#ifndef %s_OBJECTS_H\n#define %s_OBJECTS_H'%(P_,P_),
       '#define %s_NOBJ %d      /* = OBJ_COUNT de story.h (mismo orden que ObjId) */'%(P_,len(story_objects.OBJ_ORDER)),
       '#define %s_NGROUPS %d'%(P_,ng),
       '/* ObjId -> grupo de mallas (0 = ese objeto no tiene malla visible en esta escena) */',
       'static const unsigned char %s_obj_group[%s_NOBJ] = { %s };'%(LEVEL,P_,', '.join(str(obj_group.get(n,0)) for n in story_objects.OBJ_ORDER)),
       '/* estado inicial de cada grupo (1 = visible al empezar) */',
       'static const unsigned char %s_group_on[%d] = { 0%s };'%(LEVEL,ng+1,''.join(', %d'%g['on'] for g in GROUPS)),
       '/* 1 = objeto que lleva el jugador (coordenadas de camara) */',
       'static const unsigned char %s_group_viewmodel[%d] = { 0%s };'%(LEVEL,ng+1,''.join(', %d'%int(g['viewmodel']) for g in GROUPS)),
       'static const char *const %s_group_name[%d] = { ""%s };'%(LEVEL,ng+1,''.join(', "%s"'%g['name'].replace('"','_') for g in GROUPS)),
       '/* caja de cada grupo: minx,miny,minz,maxx,maxy,maxz (mundo; en la mano: espacio de camara) */',
       'static const float %s_group_bbox[%d][6] = { {0,0,0,0,0,0}%s };'%(LEVEL,ng+1,''.join(', {%s}'%','.join('%.3ff'%v for v in list(gbbox[i+1][0])+list(gbbox[i+1][1])) if (i+1) in gbbox else ', {0,0,0,0,0,0}' for i in range(ng))),
       '#endif']

if DOOR:
    lines.insert(-1,'/* puerta principal: grupo animado (giro alrededor de Y por el pivote); claves = (tiempo s, angulo rad relativo a la puerta cerrada) */')
    lines.insert(-1,'#define %s_DOOR_GROUP %d'%(P_,DOOR['group']))
    lines.insert(-1,'static const float %s_door_pivot[2] = { %.4ff, %.4ff };'%(LEVEL,DOOR['pivot'][0],DOOR['pivot'][1]))
    lines.insert(-1,'#define %s_DOOR_NKEYS %d'%(P_,len(DOOR['open'])))
    lines.insert(-1,'static const float %s_door_open[%d][2] = { %s };'%(LEVEL,len(DOOR['open']),', '.join('{%.4ff,%.4ff}'%k for k in DOOR['open'])))
    lines.insert(-1,'static const float %s_door_close[%d][2] = { %s };'%(LEVEL,len(DOOR['close']),', '.join('{%.4ff,%.4ff}'%k for k in DOOR['close'])))
else:
    lines.insert(-1,'#define %s_DOOR_GROUP 0'%P_)
open(os.path.join(OUT,LEVEL+'_objects.h'),'w').write('\n'.join(lines)+'\n')
rep=dict(terrain=terr_info,level=LEVEL,textures=len(tex_list),batches=len(batches),verts=len(V),tris=tris,bytes=len(blob),
         tex_bytes=len(tb),bbox_min=lo.round(2).tolist(),bbox_max=hi.round(2).tolist(),skipped=skipped,MAXTEX=MAXTEX)
json.dump(rep,open(os.path.join(OUT,LEVEL+'_report.json'),'w'),indent=1)
# guardar color medio por textura para previsualizar
np.save(os.path.join(OUT,LEVEL+'_texavg.npy'),np.array([t['avg'] for t in tex_list]))
rep['decimacion']=DEC_STATS
print(json.dumps(rep,indent=1))
