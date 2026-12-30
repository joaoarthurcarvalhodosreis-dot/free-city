# Armas Quaternius Ultimate Guns Pack (CC0) via poly.pizza GLB.
# Mesh exato, sem simplificar; cor baseColorFactor do material.
import trimesh, numpy as np, math
MODELS=['Pistol','SMG','Shotgun','Sniper','Revolver','AssaultRifle','ShotgunShort']
def shade(col,n):
    lx,ly,lz=-0.35,0.85,0.40; il=1/math.sqrt(lx*lx+ly*ly+lz*lz)
    d=max(0.0,(n[0]*lx+n[1]*ly+n[2]*lz)*il); f=0.55+0.55*d
    return tuple(min(255,int(c*f)) for c in col)
out=['// Armas do Quaternius (Ultimate Guns Pack, CC0 1.0)',
'// quaternius.com/packs/ultimategun.html via poly.pizza GLB.',
'// Meshes exatos, sem simplificacao. Gerado por',
'// quaternius/convert_guns.py. Eixo local: +z cano, +y cima.',
'struct QGun { const float *verts; const uint16_t *tris;',
'              const uint32_t *cols; int nverts, ntris;',
'              float len; };']
for name in MODELS:
    sc=trimesh.load(f'guns/{name}.glb')
    verts=[]; tris=[]; cols=[]
    for node in sc.graph.nodes_geometry:
        T,gname=sc.graph[node]; g=sc.geometry[gname]
        v=trimesh.transformations.transform_points(g.vertices,T)
        # modelo +x cano -> jogo +z cano, x=-z_modelo (rotacao)
        v=np.column_stack([-v[:,2],v[:,1],v[:,0]])
        base=len(verts); verts.extend(v.tolist())
        mc=g.visual.material.main_color[:3]
        col=tuple(min(255,int(round(255*((c/255)**(1/2.2))))) if c>0 else 0 for c in mc)
        for f in g.faces:
            a,b,c=[v[i] for i in f]
            n=np.cross(b-a,c-a); ln=np.linalg.norm(n) or 1; n=n/ln
            r,gg,bb=shade(col,n)
            tris.extend([base+int(f[0]),base+int(f[1]),base+int(f[2])])
            cols.append((r<<16)|(gg<<8)|bb)
    verts=np.array(verts); length=float(verts[:,2].max()-verts[:,2].min())
    print(name,len(verts),len(cols),'len',round(length,2),'z',round(float(verts[:,2].min()),2),round(float(verts[:,2].max()),2),'y',round(float(verts[:,1].min()),2),round(float(verts[:,1].max()),2))
    out.append(f'static const float QGUN_{name}_V[] = {{')
    for i in range(0,len(verts),4):
        out.append(','.join(f'{c:.5f}f' for v in verts[i:i+4] for c in v)+',')
    out.append('};')
    out.append(f'static const uint16_t QGUN_{name}_T[] = {{')
    for i in range(0,len(tris),24): out.append(','.join(str(x) for x in tris[i:i+24])+',')
    out.append('};')
    out.append(f'static const uint32_t QGUN_{name}_C[] = {{')
    for i in range(0,len(cols),10): out.append(','.join(f'0x{x:06X}' for x in cols[i:i+10])+',')
    out.append('};')
    out.append(f'static const QGun QGUN_{name} = {{QGUN_{name}_V,QGUN_{name}_T,QGUN_{name}_C,{len(verts)},{len(cols)},{length:.5f}f}};')
out.append('static const QGun *const QGUNS[7] = {&QGUN_Pistol,&QGUN_SMG,')
out.append('    &QGUN_Shotgun,&QGUN_Sniper,&QGUN_Revolver,')
out.append('    &QGUN_AssaultRifle,&QGUN_ShotgunShort};')
open('../src/guns_quaternius.h','w').write('\n'.join(out)+'\n')
