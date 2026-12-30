# Converte arvores do Stylized Tree Pack (Quaternius, CC0) para
# src/trees_quaternius.h SEM simplificar: mesmos vertices/faces
# dos OBJ. Cor de cada face amostrada da textura original no
# centroide UV (o jogo nao usa textura; cor solida por face).
# Pacote baixado do itch.io (Textured LowPoly Trees, mesmo
# pacote de 45 modelos do quaternius.com/packs/stylizedtree,
# cujo Drive estava com cota estourada).
import glob, math, os
from PIL import Image
MODELS = ['Tree_1','Tree_2','Tree_7','Tree_10',
          'Birch_2','Birch_5','Birch_9',
          'Pine_1','Pine_2','Pine_3','Pine_4','Pine_5',
          'DeadTree_1','DeadTree_7','DeadBirch_2','DeadBirch_9']
# tipo: 0 comum, 1 birch, 2 pinheiro, 3 morta
KIND = [0,0,0,0, 1,1,1, 2,2,2,2,2, 3,3,3,3]
TEX = {'Bark':'Tree_Bark.jpg','Tree_Leaves':'Tree_Leaves.png',
       'Birch_Bark':'Birch_Bark.png',
       'Birch_Leaves':'Birch_Leaves_Green.png',
       'Pine_Leaves':'Pine_Leaves.png'}
base = glob.glob('trees/*/OBJ')[0]
texdir = os.path.join(os.path.dirname(base),'Textures')
imgs = {}
for m,f in TEX.items():
    im = Image.open(os.path.join(texdir,f)).convert('RGB')
    imgs[m] = (im, im.load())
def sample(mat,u,v):
    if mat not in imgs: return 0x808080
    im,px = imgs[mat]
    x = int((u % 1.0) * (im.width-1)); y = int((1.0-(v % 1.0)) * (im.height-1))
    r,g,b = px[x,y]
    return (r<<16)|(g<<8)|b
def shade(col,n):
    lx,ly,lz=-0.35,0.85,0.40; il=1/math.sqrt(lx*lx+ly*ly+lz*lz)
    d=max(0.0,(n[0]*lx+n[1]*ly+n[2]*lz)*il)
    f=0.55+0.55*d
    r=min(255,int(((col>>16)&255)*f)); g=min(255,int(((col>>8)&255)*f)); b=min(255,int((col&255)*f))
    return (r<<16)|(g<<8)|b
out=['// Arvores do Quaternius (Stylized Tree Pack, CC0 1.0)',
     '// https://quaternius.com/packs/stylizedtree.html',
     '// Meshes EXATOS do pacote (sem simplificacao): mesmos',
     '// vertices/faces dos OBJ; cor por face amostrada da',
     '// textura original no centroide UV. Gerado por',
     '// quaternius/convert_trees.py.',
     'struct QTree { const float *verts; const uint16_t *tris;',
     '  const uint32_t *cols; int nverts, ntris, kind;',
     '  float height, ymin; };']
stats=[]
for mi,name in enumerate(MODELS):
    verts=[]; uvs=[]; faces=[]; mat=None
    for line in open(os.path.join(base,name+'.obj')):
        p=line.split()
        if not p: continue
        if p[0]=='v': verts.append(tuple(float(x) for x in p[1:4]))
        elif p[0]=='vt': uvs.append(tuple(float(x) for x in p[1:3]))
        elif p[0]=='usemtl': mat=p[1]
        elif p[0]=='f':
            idx=[]; uv=[]
            for tok in p[1:]:
                s=tok.split('/')
                idx.append(int(s[0])-1)
                uv.append(int(s[1])-1 if len(s)>1 and s[1] else -1)
            faces.append((idx,uv,mat))
    newv=[]; remap={}; tris=[]; cols=[]
    for idxs,uvidx,m in faces:
        for i in idxs:
            if i not in remap:
                remap[i]=len(newv); newv.append(verts[i])
        for k in range(1,len(idxs)-1):
            tri=[idxs[0],idxs[k],idxs[k+1]]
            a,b,c=[verts[i] for i in tri]
            u=[b[i]-a[i] for i in range(3)]; w=[c[i]-a[i] for i in range(3)]
            n=[u[1]*w[2]-u[2]*w[1],u[2]*w[0]-u[0]*w[2],u[0]*w[1]-u[1]*w[0]]
            ln=math.sqrt(sum(x*x for x in n)) or 1
            n=[x/ln for x in n]
            uvs3=[uvs[uvidx[j]] for j in (0,k,k+1) if uvidx[j]>=0]
            if uvs3:
                cu=sum(x[0] for x in uvs3)/len(uvs3)
                cv=sum(x[1] for x in uvs3)/len(uvs3)
                col=sample(m,cu,cv)
            else:
                col=0x808080
            tris += [remap[i] for i in tri]
            cols.append(shade(col,n))
    ys=[v[1] for v in newv]; height=max(ys)-min(ys)
    stats.append((name,len(newv),len(tris)//3,height))
    out.append(f'static const float QTREE_{name}_V[] = {{')
    for i in range(0,len(newv),4):
        out.append(','.join(f'{c:.5f}f' for v in newv[i:i+4] for c in v)+',')
    out.append('};')
    out.append(f'static const uint16_t QTREE_{name}_T[] = {{')
    for i in range(0,len(tris),24):
        out.append(','.join(str(x) for x in tris[i:i+24])+',')
    out.append('};')
    out.append(f'static const uint32_t QTREE_{name}_C[] = {{')
    for i in range(0,len(cols),10):
        out.append(','.join(f'0x{x:06X}' for x in cols[i:i+10])+',')
    out.append('};')
    out.append(f'static const QTree QTREE_{name} = {{QTREE_{name}_V,'
               f'QTREE_{name}_T,QTREE_{name}_C,{len(newv)},'
               f'{len(tris)//3},{KIND[mi]},{height:.4f}f,{min(ys):.4f}f}};')
out.append('static const QTree *const QTREES[%d] = {%s};' %
           (len(MODELS), ','.join('&QTREE_'+m for m in MODELS)))
out.append(f'static const int QTREE_N = {len(MODELS)};')
open('../src/trees_quaternius.h','w').write('\n'.join(out)+'\n')
for s in stats: print(s)
print('header bytes', os.path.getsize('../src/trees_quaternius.h'))
