import json,struct,glob,os,math
root='modelos-origem/cidade-livre-modelos'
files=[]
for cat in ['veiculos','armas','mundo']:
 for f in sorted(glob.glob(f'{root}/{cat}/*.glb')):files.append(f)
def code(name):
 if name.startswith('roda'):return 1
 if name in ('guidao',):return 2
 if name in ('helice','rotor'):return 3
 if name=='rotor_cauda':return 4
 if name.startswith('porta') or name in ('portao','tampa','tampa_e','tampa_d','gaveta'):return 5
 if name in ('torre',):return 6
 if name in ('canhao','canos'):return 7
 if name in ('clarao','chama','led','fumaca_1','fumaca_2','fumaca_3','lampada','farol','imagem','aviso','luz_vermelha','luz_amarela','luz_verde','luzes_a','luzes_b','agua'):return 8
 if name.startswith('perna'):return 9
 if name.startswith('cauda'):return 10
 if name.startswith('asa'):return 11
 if name in ('cabeca','mandibula','copa','manga','radar','ventilador','pedivela','pedal_d','pedal_e'):return 12
 return 0
out=['// v1.2.30 modelos cidade-livre-modelos (Arthur): geometria/cores GLB exatas, sem decimacao.','struct CPart{const float*v;const uint32_t*c;uint16_t nv,nt;uint8_t code;float px,py,pz;};','struct CModel{const CPart*parts;uint8_t nparts;float minx,miny,minz,maxx,maxy,maxz;};']
models=[]
for fi,f in enumerate(files):
 d=open(f,'rb').read();n=struct.unpack('<I',d[12:16])[0];j=json.loads(d[20:20+n]);off=20+n;blen=struct.unpack('<I',d[off:off+4])[0];bin=d[off+8:off+8+blen]
 def acc(i):
  a=j['accessors'][i];bv=j['bufferViews'][a['bufferView']];start=bv.get('byteOffset',0)+a.get('byteOffset',0);comp={5126:'f',5123:'H',5125:'I'}[a['componentType']];cnt={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']];fmt='<'+comp*cnt;sz=struct.calcsize(fmt);stride=bv.get('byteStride',sz)
  return [struct.unpack_from(fmt,bin,start+k*stride) for k in range(a['count'])]
 # world transforms simple hierarchy
 nodes=j['nodes'];parent={}
 for i,node in enumerate(nodes):
  for c in node.get('children',[]):parent[c]=i
 def xform(i):
  chain=[]
  while True:
   chain.append(i)
   if i not in parent:break
   i=parent[i]
  # compose translation/rotation/scale root->node, return function and pivot world translation of node origin
  mats=[]
  for idx in reversed(chain):
   nd=nodes[idx];t=nd.get('translation',[0,0,0]);q=nd.get('rotation',[0,0,0,1]);s=nd.get('scale',[1,1,1])
   x,y,z,w=q;R=[[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]]
   mats.append((R,s,t))
  def apply(p):
   p=list(p)
   for R,s,t in reversed(mats):
    p=[p[k]*s[k] for k in range(3)];p=[sum(R[r][k]*p[k] for k in range(3))+t[r] for r in range(3)]
   return p
  return apply,apply([0,0,0])
 name=os.path.splitext(os.path.basename(f))[0].upper();parts=[];bounds=[1e9]*3+[-1e9]*3
 for ni,node in enumerate(nodes):
  if 'mesh' not in node:continue
  apply,pivot=xform(ni);verts=[];cols=[]
  for prim in j['meshes'][node['mesh']]['primitives']:
   pos=acc(prim['attributes']['POSITION']);idx=acc(prim['indices']) if 'indices' in prim else [(i,) for i in range(len(pos))]
   mat=j['materials'][prim['material']]['pbrMetallicRoughness']['baseColorFactor']
   col=0
   for k in range(3):col=(col<<8)|max(0,min(255,round(math.sqrt(max(0,mat[k]))*255)))
   for ix in idx:
    p=apply(pos[ix[0]]);verts.append(p)
    for k in range(3):bounds[k]=min(bounds[k],p[k]);bounds[k+3]=max(bounds[k+3],p[k])
   cols += [col]*(len(idx)//3)
  vn=f'CM_{name}_P{ni}_V';cn=f'CM_{name}_P{ni}_C'
  out.append(f"static const float {vn}[]={{{','.join(f'{x:.4f}f' for p in verts for x in p)}}};")
  out.append(f"static const uint32_t {cn}[]={{{','.join(hex(c) for c in cols)}}};")
  parts.append(f"{{{vn},{cn},{len(verts)},{len(cols)},{code(node.get('name',''))},{pivot[0]:.4f}f,{pivot[1]:.4f}f,{pivot[2]:.4f}f}}")
 out.append(f"static const CPart CM_{name}_PARTS[]={{{','.join(parts)}}};")
 models.append((name,bounds))
 print(name,'bounds',[round(x,2) for x in bounds],'parts',len(parts))
out.append('enum CModelId{'+','.join('CMI_'+m[0] for m in models)+',CMI_COUNT};')
out.append('static const CModel CMODELS[CMI_COUNT]={'+','.join('{CM_%s_PARTS,%d,%s}'%(m[0],0,','.join(f'{x:.3f}f' for x in m[1])) for m in models)+'};')
# fix nparts placeholder via counts embedded? regenerate counts from parts arrays using sizeof in initializer not allowed? const array sizeof works
out[-1]='static const CModel CMODELS[CMI_COUNT]={'+','.join('{CM_%s_PARTS,(uint8_t)(sizeof(CM_%s_PARTS)/sizeof(CPart)),%s}'%(m[0],m[0],','.join(f'{x:.3f}f' for x in m[1])) for m in models)+'};'
open('src/models_cidade.h','w').write('\n'.join(out)+'\n')
print('models',len(models),'bytes',os.path.getsize('src/models_cidade.h'))
