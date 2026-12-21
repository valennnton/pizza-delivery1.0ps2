"""Lector de AnimationClip de Unity 3.5 (solo rotacion y posicion por hueso; sirve para clips que son una pose fija)."""
import struct
import numpy as np
from meshdec import rstr
def parse_clip(b, off, size):
    """devuelve dict(name, rot={ruta: quat(x,y,z,w) de la ULTIMA clave}, pos={ruta: vec3}, dur=duracion, consumed=bytes leidos, size=size)"""
    name, p = rstr(b, off); p += 4                     # + m_UseHighQualityCurve (bool alineado)
    rot, pos, dur, rotkeys = {}, {}, 0.0, {}
    n = struct.unpack_from('<I', b, p)[0]; p += 4
    for _ in range(n):                                  # QuaternionCurve: claves de 13 floats (t, valor x4, inSlope x4, outSlope x4)
        nk = struct.unpack_from('<I', b, p)[0]; p += 4
        keys = np.frombuffer(b, '<f4', nk * 13, p).reshape(nk, 13); p += nk * 52
        p += 8; path, p = rstr(b, p)
        rot[path] = keys[-1, 1:5].astype(float); rotkeys[path] = keys[:, :5].astype(float).copy(); dur = max(dur, float(keys[-1, 0]))
    n = struct.unpack_from('<I', b, p)[0]; p += 4
    for _ in range(n):                                  # Vector3Curve: claves de 10 floats (t, valor x3, inSlope x3, outSlope x3)
        nk = struct.unpack_from('<I', b, p)[0]; p += 4
        keys = np.frombuffer(b, '<f4', nk * 10, p).reshape(nk, 10); p += nk * 40
        p += 8; path, p = rstr(b, p)
        pos[path] = keys[-1, 1:4].astype(float); dur = max(dur, float(keys[-1, 0]))
    return dict(name=name, rot=rot, rotkeys=rotkeys, pos=pos, dur=dur, consumed=p - off, size=size)
if __name__ == '__main__':
    import sys; from unity9 import parse
    U = sys.argv[1].rstrip('/') + '/'; sa = parse(U + 'sharedassets2.assets')
    for pid in (472, 473, 468, 469):
        o = [x for x in sa['objs'] if x[0] == pid][0]; c = parse_clip(sa['b'], o[1], o[2])
        print('%-10s rot=%d pos=%d dur=%.3f s | leidos %d de %d bytes (el resto: escala, floats, eventos)' % (c['name'], len(c['rot']), len(c['pos']), c['dur'], c['consumed'], c['size']))
