# Universal Animation Library Standard (Quaternius, CC0 1.0).
# Le o GLB sem root motion (UAL1_Standard.glb) do zip que o
# Arthur enviou, amostra as curvas reais das animacoes uteis
# ao Free City e gera src/animations_quaternius.h: posicoes
# globais de 18 juntas do esqueleto simples do jogo, em mm
# (int16), ja retargetadas p/ os eixos do jogo (+x direita,
# +y cima, +z frente) e escala dos personagens procedurais.
# Uso: python3 quaternius/convert_ual.py <zip-ou-glb>
import json, math, struct, sys, zipfile

JOINTS = ['pelvis', 'spine_03', 'neck_01', 'Head',
          'upperarm_l', 'lowerarm_l', 'hand_l',
          'upperarm_r', 'lowerarm_r', 'hand_r',
          'thigh_l', 'calf_l', 'foot_l', 'ball_l',
          'thigh_r', 'calf_r', 'foot_r', 'ball_r']
# enum, nome no GLB, fps de amostragem, loop, offset y, offset z
CLIPS = [
    ('IDLE',        'Idle_Loop',          8,  True,  0.0,  0.05),
    ('TALK',        'Idle_Talking_Loop',  8,  True,  0.0,  0.05),
    ('WALK',        'Walk_Loop',          12, True,  0.0,  0.05),
    ('JOG',         'Jog_Fwd_Loop',       12, True,  0.0,  0.05),
    ('SPRINT',      'Sprint_Loop',        12, True,  0.0,  0.05),
    ('CROUCH_IDLE', 'Crouch_Idle_Loop',   8,  True,  0.0,  0.10),
    ('CROUCH_FWD',  'Crouch_Fwd_Loop',    12, True,  0.0,  0.10),
    ('JUMP_START',  'Jump_Start',         12, False, 0.0,  0.05),
    ('JUMP_LOOP',   'Jump_Loop',          8,  True,  0.0,  0.05),
    ('JUMP_LAND',   'Jump_Land',          12, False, 0.0,  0.05),
    ('PUNCH_JAB',   'Punch_Jab',          12, False, 0.0,  0.05),
    ('PUNCH_CROSS', 'Punch_Cross',        12, False, 0.0,  0.05),
    ('PISTOL_IDLE', 'Pistol_Idle_Loop',   10, True,  0.0,  0.05),
    ('AIM_DOWN',    'Pistol_Aim_Down',    12, False, 0.0,  0.05),
    ('AIM_NEUTRAL', 'Pistol_Aim_Neutral', 12, False, 0.0,  0.05),
    ('AIM_UP',      'Pistol_Aim_Up',      12, False, 0.0,  0.05),
    ('PISTOL_SHOOT','Pistol_Shoot',       12, False, 0.0,  0.05),
    ('PISTOL_RELOAD','Pistol_Reload',     12, False, 0.0,  0.05),
    ('DRIVING',     'Driving_Loop',       8,  True,  0.0,  0.28),
    ('SITTING_IDLE','Sitting_Idle_Loop',  8,  True,  0.0,  0.28),
    ('SITTING_ENTER','Sitting_Enter',     12, False, 0.0,  0.28),
    ('SITTING_EXIT','Sitting_Exit',       12, False, 0.0,  0.28),
    ('DEATH',       'Death01',            12, False, 0.02, 0.22),
    ('HIT_CHEST',   'Hit_Chest',          12, False, 0.0,  0.05),
    ('HIT_HEAD',    'Hit_Head',           12, False, 0.0,  0.05),
    ('SWIM_FWD',    'Swim_Fwd_Loop',      12, True,  0.50, 0.10),
    ('SWIM_IDLE',   'Swim_Idle_Loop',     8,  True,  0.18, 0.10),
    ('ROLL',        'Roll',               12, False, 0.05, 0.0),
    ('INTERACT',    'Interact',           10, False, 0.0,  0.05),
]
SCALE = 1.05  # proporcao dos personagens procedurais do jogo

def load_glb(path):
    if path.endswith('.zip'):
        z = zipfile.ZipFile(path)
        names = [n for n in z.namelist()
                 if n.endswith('UAL1_Standard.glb')]
        assert names, 'UAL1_Standard.glb nao encontrado no zip'
        return z.read(names[0])
    return open(path, 'rb').read()

data = load_glb(sys.argv[1])
ln = struct.unpack('<I', data[12:16])[0]
g = json.loads(data[20:20 + ln])
off = 20 + ln
bln = struct.unpack('<I', data[off:off + 4])[0]
binbuf = data[off + 8:off + 8 + bln]

CTYPE = {5120: 'b', 5121: 'B', 5122: 'h', 5123: 'H',
         5125: 'I', 5126: 'f'}
NCOMP = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}
def accessor(i):
    a = g['accessors'][i]
    bv = g['bufferViews'][a['bufferView']]
    fmt = CTYPE[a['componentType']]
    n = NCOMP[a['type']]
    stride = bv.get('byteStride', struct.calcsize(fmt) * n)
    base = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
    out = []
    for k in range(a['count']):
        out.append(struct.unpack_from('<' + fmt * n, binbuf,
                                      base + k * stride))
    return out

nodes = g['nodes']
parent = {}
for i, n in enumerate(nodes):
    for c in n.get('children', []):
        parent[c] = i
name2idx = {n.get('name'): i for i, n in enumerate(nodes)}

def qmul(a, b):
    ax, ay, az, aw = a; bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)

def qrot(q, v):
    # v' = q * v * q^-1 (q unitario)
    x, y, z, w = q
    ix = w * v[0] + y * v[2] - z * v[1]
    iy = w * v[1] + z * v[0] - x * v[2]
    iz = w * v[2] + x * v[1] - y * v[0]
    iw = -x * v[0] - y * v[1] - z * v[2]
    return (ix * w + iw * -x + iy * -z - iz * -y,
            iy * w + iw * -y + iz * -x - ix * -z,
            iz * w + iw * -z + ix * -y - iy * -x)

def sample(times, vals, t, is_quat):
    if t <= times[0]:
        return vals[0]
    if t >= times[-1]:
        return vals[-1]
    lo, hi = 0, len(times) - 1
    while hi - lo > 1:
        mid = (lo + hi) // 2
        if times[mid] <= t: lo = mid
        else: hi = mid
    f = (t - times[lo]) / max(1e-6, times[hi] - times[lo])
    a, b = vals[lo], vals[hi]
    if is_quat:
        dot = sum(a[i] * b[i] for i in range(4))
        if dot < 0:
            b = tuple(-c for c in b); dot = -dot
        if dot > 0.9995:
            r = tuple(a[i] + f * (b[i] - a[i]) for i in range(4))
        else:
            th = math.acos(min(1.0, dot)); s = math.sin(th)
            wa = math.sin((1 - f) * th) / s
            wb = math.sin(f * th) / s
            r = tuple(wa * a[i] + wb * b[i] for i in range(4))
        il = 1.0 / math.sqrt(sum(c * c for c in r))
        return tuple(c * il for c in r)
    return tuple(a[i] + f * (b[i] - a[i]) for i in range(len(a)))

def pose_at(anim, t):
    # TRS local de cada no: bind pose + canais da animacao
    trs = {}
    for i, n in enumerate(nodes):
        trs[i] = [tuple(n.get('translation', (0, 0, 0))),
                  tuple(n.get('rotation', (0, 0, 0, 1))),
                  tuple(n.get('scale', (1, 1, 1)))]
    for ch in anim['channels']:
        s = anim['samplers'][ch['sampler']]
        times = [x[0] for x in accessor(s['input'])]
        vals = accessor(s['output'])
        path = ch['target']['path']
        node = ch['target']['node']
        if path == 'translation':
            trs[node][0] = sample(times, vals, t, False)
        elif path == 'rotation':
            trs[node][1] = sample(times, vals, t, True)
        elif path == 'scale':
            trs[node][2] = sample(times, vals, t, False)
    glob = {}
    def solve(i):
        if i in glob:
            return glob[i]
        t_, q_, s_ = trs[i]
        if i in parent:
            pt, pq, ps = solve(parent[i])
            scaled = tuple(t_[k] * ps[k] for k in range(3))
            r = qrot(pq, scaled)
            gt = tuple(pt[k] + r[k] for k in range(3))
            gq = qmul(pq, q_)
            gs = tuple(ps[k] * s_[k] for k in range(3))
        else:
            gt, gq, gs = t_, q_, s_
        glob[i] = (gt, gq, gs)
        return glob[i]
    return {j: solve(name2idx[j])[0] for j in JOINTS}

anims = {a['name']: a for a in g['animations']}
out = ['// Animacoes da Universal Animation Library Standard',
       '// (Quaternius, CC0 1.0 - ver License.txt do pacote).',
       '// Curvas reais do GLB sem root motion, amostradas e',
       '// retargetadas p/ as 18 juntas dos personagens',
       '// procedurais do jogo (mm, int16; +x direita, +y cima,',
       '// +z frente). Gerado por quaternius/convert_ual.py a',
       '// partir do zip enviado pelo Arthur. Nao editar a mao.',
       'enum QAnimJoint { QJ_PELVIS = 0, QJ_CHEST, QJ_NECK,',
       '    QJ_HEAD, QJ_SHOULDER_L, QJ_ELBOW_L, QJ_WRIST_L,',
       '    QJ_SHOULDER_R, QJ_ELBOW_R, QJ_WRIST_R, QJ_HIP_L,',
       '    QJ_KNEE_L, QJ_ANKLE_L, QJ_TOE_L, QJ_HIP_R,',
       '    QJ_KNEE_R, QJ_ANKLE_R, QJ_TOE_R, QJ_COUNT };',
       'struct QAnimClip { const int16_t *data; uint8_t frames;',
       '                   float dur; bool loop; };']
meta = []
total = 0
for enum, name, fps, loop, yoff, zoff in CLIPS:
    anim = anims[name]
    dur = 0.0
    for ch in anim['channels']:
        s = anim['samplers'][ch['sampler']]
        dur = max(dur, g['accessors'][s['input']]['max'][0])
    frames = max(2, min(36, int(round(dur * fps))))
    vals = []
    for f in range(frames):
        t = dur * f / frames if loop else dur * f / (frames - 1)
        pose = pose_at(anim, t)
        for j in JOINTS:
            x, y, z = pose[j]
            vals += [int(round(-x * SCALE * 1000)),
                     int(round((y * SCALE + yoff) * 1000)),
                     int(round((z * SCALE + zoff) * 1000))]
    total += len(vals) * 2
    out.append('static const int16_t QANIM_%s[] = {' % enum)
    for i in range(0, len(vals), 18):
        out.append(','.join(str(v) for v in vals[i:i + 18]) + ',')
    out.append('};')
    meta.append((enum, frames, dur, loop))
    print(enum, name, 'dur %.3f' % dur, 'frames', frames)
out.append('enum QAnim {')
for enum, _, _, _ in meta:
    out.append('    QANIM_%s_I,' % enum)
out.append('    QANIM_COUNT };')
out.append('static const QAnimClip QANIM_CLIPS[QANIM_COUNT] = {')
for enum, frames, dur, loop in meta:
    out.append('    { QANIM_%s, %d, %.4ff, %s },' %
               (enum, frames, dur, 'true' if loop else 'false'))
out.append('};')
open('src/animations_quaternius.h', 'w').write('\n'.join(out) + '\n')
print('total bytes de dados:', total)
