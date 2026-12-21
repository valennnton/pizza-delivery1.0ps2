"""Resuelve a que GameObject de la escena apunta cada campo publico de los scripts de la historia
(p.ej. PlacePizza.corpseOfMia -> 'MiaStuckOnWall'). Lee los MonoBehaviour serializados: despues de un encabezado fijo
(GO 8 bytes, enabled 4, script 8, nombre) los campos publicos van en orden de declaracion; cada referencia = 8 bytes."""
import sys,os,struct
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import scenes
from meshdec import rstr
from fieldtypes import load_fields
# mismo orden que enum ObjId en ps2/src/story.h (se comprueba en tests/host_objects.cpp)
OBJ_ORDER=['PIZZA_ON_HAND','PIZZA_BOX','PIZZA_OPENED','CANDLE_WITH_PLAYER','CANDLE_ON_TABLE','ELECTRICITY','CORPSE_OF_MIA',
           'MIA_CORPSE','CORPSE_OF_MAN','BLOCK1','MAIN_DOOR','TV_NOISE','CELL_PHONE','MIA_BODY','LURKER','JEEP','PIZZA_PIECES','OPEN_PIZZA']
FIELD_MAP={
 'PIZZA_ON_HAND':[('PlacePizza','pizzaOnHand')], 'PIZZA_BOX':[('PlacePizza','pizzaBox'),('roomTrigger','pizzaBox')],
 'PIZZA_OPENED':[('roomTrigger','pizzaOpened')], 'CANDLE_WITH_PLAYER':[('PlacePizza','candleWithPlayer')],
 'CANDLE_ON_TABLE':[('PlacePizza','candleOnTable')], 'ELECTRICITY':[('PlacePizza','electricity')],
 'CORPSE_OF_MIA':[('PlacePizza','corpseOfMia')], 'MIA_CORPSE':[('DoorOpenClose','miaCorpse')],
 'CORPSE_OF_MAN':[('DoorOpenClose','corpseOfMan')], 'BLOCK1':[('PlacePizza','block1')],
 'TV_NOISE':[('lobbyTrigger','tvNoise'),('attendPhone','tvNoise')], 'CELL_PHONE':[('attendCell','cellPhone')],
 'LURKER':[('attendPhone','lurker')], 'JEEP':[('attendCell','jeep'),('cupboardSearch','jeep')],
 'PIZZA_PIECES':[('cupboardSearch','pizzaPieces')], 'OPEN_PIZZA':[('cupboardSearch','openPizza')],
 'MIA_BODY':[('attendCell','rigidBody')],   # Rigidbody: se resuelve a su GameObject
}
def object_roots(U,level):
    """{nombre_de_objeto_de_historia: pathID del GameObject raiz} para la escena; {} si no hay scripts de historia"""
    scenes.U=U
    FIELDS=load_fields(U)
    d,gos,tr,mb=scenes.load_level(level); b=d['b']; ext=d['ext']
    found={}   # (script,campo) -> (tipo,pid)
    for o in d['objs']:
        if o[3]!=114: continue
        p=o[1]; sf,sp=struct.unpack_from('<ii',b,p+12)
        sn=scenes.script_name.get(sp,'?') if sf>0 and ext[sf-1]=='sharedassets0.assets' else '?'
        if sn not in FIELDS: continue
        fl=[(n,t) for n,t,fg in FIELDS[sn] if fg&7==6]
        if not fl or any(t not in('UnityEngine.GameObject','UnityEngine.AudioSource','UnityEngine.Rigidbody') for n,t in fl): continue
        q=p+20; nm,q=rstr(b,q)
        for n,t in fl:
            fid,pid=struct.unpack_from('<ii',b,q); q+=8
            if pid: found[(sn,n)]=(t,pid)
    roots={}
    objs={o[0]:o for o in d['objs']}
    for name,fields in FIELD_MAP.items():
        for sn,fn in fields:
            if (sn,fn) not in found: continue
            t,pid=found[(sn,fn)]
            if t=='UnityEngine.GameObject' and pid in gos: roots[name]=pid; break
            if t=='UnityEngine.Rigidbody' and pid in objs:            # componente -> su GameObject
                go=struct.unpack_from('<ii',b,objs[pid][1])[1]
                if go in gos: roots[name]=go; break
    return roots
if __name__=='__main__':
    U=sys.argv[1].rstrip('/')+'/'
    for lv in sys.argv[2:]:
        r=object_roots(U,lv); d,gos,tr,mb=scenes.load_level(lv)
        print(lv,{k:gos[v]['name'] for k,v in r.items()})
