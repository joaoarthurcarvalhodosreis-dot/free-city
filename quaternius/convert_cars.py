# Converte os OBJ do Realistic Car Pack (Quaternius, CC0) para
# src/cars_quaternius.h SEM simplificar nem redesenhar: mesmos
# vertices e faces (quad vira 2 triangulos), cores Kd do MTL.
import glob, math, os
MODELS = ['NormalCar1','NormalCar2','SportsCar','SportsCar2','SUV','Taxi','Cop']
def parse_mtl(path):
    mats={}; cur=None
    for line in open(path):
        p=line.split()
        if not p: continue
        if p[0]=='newmtl': cur=p[1]
        elif p[0]=='Kd' and cur:
            kd=[float(x) for x in p[1:4]]
            rgb=[min(255,int(round(255*(c**(1/2.2))))) if c>0 else 0 for c in kd]
            mats[cur]=(rgb[0]<<16)|(rgb[1]<<8)|rgb[2]
    return mats
def shade(col,n):
    # luz direcional fixa, igual ao espirito das caixas do jogo
    lx,ly,lz=-0.35,0.85,0.40; il=1/math.sqrt(lx*lx+ly*ly+lz*lz)
    d=max(0.0,(n[0]*lx+n[1]*ly+n[2]*lz)*il)
    f=0.52+0.58*d
    r=min(255,int(((col>>16)&255)*f)); g=min(255,int(((col>>8)&255)*f)); b=min(255,int((col&255)*f))
    return (r<<16)|(g<<8)|b
out=[]
out.append('// Carros do Quaternius (Realistic Car Pack, CC0 1.0)')
out.append('// https://quaternius.itch.io/lowpoly-cars')
out.append('// Meshes EXATOS do pacote (sem simplificacao): mesmos')
out.append('// vertices/faces dos OBJ, cores Kd dos MTL. Gerado por')
out.append('// quaternius/convert_cars.py. Partes: 0 corpo, 1 rodas')
out.append('// traseiras, 2 roda diant. esquerda, 3 diant. direita.')
out.append('struct QCarPart { int v0, vn, t0, tn; float cx, cy, cz; };')
out.append('struct QCar { const float *verts; const uint16_t *tris;')
out.append('              const uint32_t *cols; QCarPart part[4];')
out.append('              float half_l; int ntris; };')
stats=[]
for name in MODELS:
    obj=glob.glob(f'cars/*/OBJ/{name}.obj')[0]
    mats=parse_mtl(obj.replace('.obj','.mtl'))
    verts=[]; parts=[]; cur=None; mat=None
    for line in open(obj):
        p=line.split()
        if not p: continue
        if p[0]=='v': verts.append(tuple(float(x) for x in p[1:4]))
        elif p[0]=='o': cur={'name':p[1],'faces':[]}; parts.append(cur)
        elif p[0]=='usemtl': mat=p[1]
        elif p[0]=='f': cur['faces'].append(([int(x.split('/')[0])-1 for x in p[1:]],mat))
    assert len(parts)==4, (name,len(parts))
    # ordem: corpo, traseiras, diant esq, diant dir
    def rank(pt):
        n=pt['name']
        return 1 if 'BackWheel' in n else 2 if 'FrontLeft' in n else 3 if 'FrontRight' in n else 0
    parts.sort(key=rank)
    newv=[]; remap={}; tris=[]; cols=[]; pinfo=[]
    for pt in parts:
        v0=len(newv); t0=len(tris)//3
        used=[]
        for idxs,m in pt['faces']:
            for i in idxs:
                if i not in remap:
                    remap[i]=len(newv); newv.append(verts[i]); used.append(verts[i])
            for k in range(1,len(idxs)-1):
                tri=[idxs[0],idxs[k],idxs[k+1]]
                a,b,c=[verts[i] for i in tri]
                u=[b[i]-a[i] for i in range(3)]; w=[c[i]-a[i] for i in range(3)]
                n=[u[1]*w[2]-u[2]*w[1],u[2]*w[0]-u[0]*w[2],u[0]*w[1]-u[1]*w[0]]
                ln=math.sqrt(sum(x*x for x in n)) or 1
                n=[x/ln for x in n]
                tris += [remap[i] for i in tri]
                cols.append(shade(mats.get(m,0x808080),n))
        # centro da parte (bbox) p/ girar/estercar roda
        pts=[verts[i] for idxs,m in pt['faces'] for i in idxs]
        ctr=[(min(p[a] for p in pts)+max(p[a] for p in pts))/2 for a in range(3)]
        pinfo.append((v0,len(newv)-v0,t0,len(tris)//3-t0,ctr))
    half_l=max(abs(v[2]) for v in newv)
    stats.append((name,len(newv),len(tris)//3))
    out.append(f'static const float QCAR_{name}_V[] = {{')
    for i in range(0,len(newv),4):
        out.append(','.join(f'{c:.5f}f' for v in newv[i:i+4] for c in v)+',')
    out.append('};')
    out.append(f'static const uint16_t QCAR_{name}_T[] = {{')
    for i in range(0,len(tris),24):
        out.append(','.join(str(x) for x in tris[i:i+24])+',')
    out.append('};')
    out.append(f'static const uint32_t QCAR_{name}_C[] = {{')
    for i in range(0,len(cols),10):
        out.append(','.join(f'0x{x:06X}' for x in cols[i:i+10])+',')
    out.append('};')
    parts_s=','.join('{%d,%d,%d,%d,%.5ff,%.5ff,%.5ff}'%(a,b,c,d,e[0],e[1],e[2]) for a,b,c,d,e in pinfo)
    out.append(f'static const QCar QCAR_{name} = {{QCAR_{name}_V,QCAR_{name}_T,QCAR_{name}_C,{{{parts_s}}},{half_l:.5f}f,{len(tris)//3}}};')
out.append('static const QCar *const QCARS[7] = {&QCAR_NormalCar1,&QCAR_NormalCar2,')
out.append('    &QCAR_SportsCar,&QCAR_SportsCar2,&QCAR_SUV,&QCAR_Taxi,&QCAR_Cop};')
open('../src/cars_quaternius.h','w').write('\n'.join(out)+'\n')
for s in stats: print(s)
print('header bytes', os.path.getsize('../src/cars_quaternius.h'))
