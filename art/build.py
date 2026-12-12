# Run with: blender --background --python build.py
# Builds every fighter, weapon and animation, saves rewinders.blend to look at and change, and writes art.bin, which goes inside the game.
import bpy, bmesh, sys, os, struct, math
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here)
import body, fighters, moves, fight, victory
from body import BONES, PARENT, HEAD, END, MATS, G
from mathutils import Quaternion, Vector
from mathutils.bvhtree import BVHTree
FPS = 60
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene; scene.render.fps = FPS
fighters.everything()

# --- models
deps = bpy.context.evaluated_depsgraph_get()
models = {}
for ob in list(scene.objects):
    if "bones" in ob: models.setdefault(ob["model"], []).append(ob)
mats = list(MATS)
out = [struct.pack("<4sI", b"RWA2", len(mats))]
for m in mats: out.append(struct.pack("<3fI", *MATS[m][0], MATS[m][1]))

def game(v): return Vector((v.x, v.z, -v.y))
def away(p, b):  # how far a point is from a bone
    a, e = Vector(HEAD[b]), Vector(END[BONES[b]]); d = e - a
    return (p - (a + d * max(0, min(1, (p - a).dot(d) / max(d.dot(d), 1e-9))))).length
def weigh(p, names):  # skin follows its nearest bone, shading into the next nearest
    if len(names) == 1: return [(BONES.index(names[0]), 255)]
    blend = .02 if "knucL" in names or "knucR" in names else .09 if "thighL" in names and "thighR" in names else .13 if "belly" in names else .065
    d = sorted((away(p, BONES.index(n)), BONES.index(n)) for n in names)
    w = [(b, max(0, 1 - (l - d[0][0]) / blend) ** 2) for l, b in d[:4]]
    total = sum(x for _, x in w); w = [(b, int(round(x / total * 255))) for b, x in w if x / total > .01]
    w[0] = (w[0][0], w[0][1] + 255 - sum(x for _, x in w))
    return w
rays = []
for i in range(28):
    c = (i + .5) / 28; r = math.sqrt(c); th = i * 2.399963; rays.append(Vector((math.cos(th) * r, math.sin(th) * r, math.sqrt(1 - c))))
out.append(struct.pack("<I", len(models)))
baked = {}
for name in sorted(models):
    parts = []
    for ob in models[name]:
        me = bpy.data.meshes.new_from_object(ob.evaluated_get(deps)); me.transform(ob.matrix_world)
        bm = bmesh.new(); bm.from_mesh(me)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.0003); bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=.0003)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bmesh.ops.triangulate(bm, faces=bm.faces)
        for f in bm.faces: f.smooth = True
        bm.to_mesh(me); bm.free()
        if ob["smooth"] < 180: me.set_sharp_from_angle(angle=math.radians(ob["smooth"]))
        parts.append((ob, me))
    vs, fs = [], []
    for _, me in parts: o = len(vs); vs += [v.co.copy() for v in me.vertices]; fs += [[i + o for i in p.vertices] for p in me.polygons]
    tree = BVHTree.FromPolygons(vs, fs)
    table, rows, index = {}, [], []
    bv, bf, bw = [], [], []
    for ob, me in parts:
        names = ob["bones"].split(","); mat = mats.index(ob["mat"]); nor = me.corner_normals
        info = []
        for v in me.vertices:
            n = v.normal; t = n.orthogonal().normalized(); u = n.cross(t); dark = 0
            for r in rays:
                hit = tree.ray_cast(v.co + n * .004, t * r.x + u * r.y + n * r.z, .09)
                if hit[0] is not None: dark += 1 - hit[3] / .09
            info.append((weigh(game(v.co), names), max(0.15, 1 - 1.15 * dark / len(rays))))
        o = len(bv); bv += [v.co.copy() for v in me.vertices]; bf += [[i + o for i in p.vertices] for p in me.polygons]; bw += [(w, ob["mat"]) for w, _ in info]
        for tri in me.polygons:
            for li in tri.loop_indices:
                vi = me.loops[li].vertex_index; p = game(me.vertices[vi].co); n = game(nor[li].vector); w, ao = info[vi]
                bs = [b for b, _ in w] + [0] * (4 - len(w)); ws = [x for _, x in w] + [0] * (4 - len(w))
                raw = struct.pack("<3h3bBB4B4B", *[int(round(c * 8192)) for c in p], *[int(round(max(-1, min(1, c)) * 127)) for c in n], mat, int(ao * 255), *bs, *ws)
                if raw not in table: table[raw] = len(rows); rows.append(raw)
                index.append(table[raw])
        bpy.data.meshes.remove(me)
    baked[name] = (bv, bf, bw)
    out.append(struct.pack("<16sII", name.encode(), len(rows), len(index))); out.extend(rows); out.append(struct.pack(f"<{len(index)}I", *index))
    print(name, len(index) // 3, "triangles")

# --- animations
arm = bpy.data.objects.new("rig", bpy.data.armatures.new("rig")); scene.collection.objects.link(arm)
bpy.context.view_layer.objects.active = arm; bpy.ops.object.mode_set(mode='EDIT')
for i, b in enumerate(BONES):
    e = arm.data.edit_bones.new(b); e.head = G(HEAD[i]); e.tail = e.head + Vector((0, .1, 0)); e.roll = 0
    if PARENT[i] >= 0: e.parent = arm.data.edit_bones[BONES[PARENT[i]]]
bpy.ops.object.mode_set(mode='OBJECT')
for pb in arm.pose.bones: pb.rotation_mode = 'QUATERNION'
def turn(e):  # degrees about the game's axes, as a Blender quaternion
    x, y, z = (math.radians(v) for v in e)
    q = Quaternion((0, 1, 0), y) @ Quaternion((1, 0, 0), x) @ Quaternion((0, 0, 1), z)
    return Quaternion((q.w, q.x, -q.z, q.y))
def spread(p):  # shares each bend between neighbouring bones, the way a real spine and shoulder do
    p = dict(p)
    c = p.get("chest", (0, 0, 0)); p["belly"] = tuple(v * .42 for v in c); p["chest"] = tuple(v * .6 for v in c)
    h = p.get("head", (0, 0, 0)); p["neck"] = tuple(v * .4 for v in h); p["head"] = tuple(v * .62 for v in h)
    for s, L in ((1, "L"), (-1, "R")):
        a = p.get("arm" + L, (0, 0, 0)); k = (max(-6, min(14, a[0] * .12)), max(-10, min(10, a[1] * .18)), max(-20, min(20, a[2] * .2)))
        p["clav" + L] = k; p["arm" + L] = tuple(u - v for u, v in zip(a, k))
        p["knuc" + L] = (0, 0, 80 * s); p["tip" + L] = (0, 0, 92 * s)
    p["loc"] = tuple(v * 1.2 for v in p.get("loc", (0, 0, 0)))
    return p
GROUNDED = {"idle", "walk", "land", "stun", "block", "kick", "phase", "winner"} | set(victory.CLIPS) | {f"{n}{g}" for n in ("jabL", "jabR", "hook", "smash", "charge") for g in range(4)}
def lowest(hip, rot):  # the height of the lower foot
    at, turned, low = {}, {}, 9
    for i, b in enumerate(BONES):
        q = rot[b]
        if PARENT[i] < 0: at[b] = hip; turned[b] = q
        else: up = BONES[PARENT[i]]; at[b] = at[up] + turned[up] @ (Vector(HEAD[i]) - Vector(HEAD[PARENT[i]])); turned[b] = turned[up] @ q
        if b.startswith("foot"):
            for z in (.06, -.16): low = min(low, (at[b] + turned[b] @ Vector((0, -HEAD[i][1] + (.03 if z < 0 else 0), z - HEAD[i][2]))).y)
    return low
arm.animation_data_create()
clips = []
for name, (secs, loop, keys) in {**moves.CLIPS, **fight.CLIPS, **victory.CLIPS}.items():
    act = bpy.data.actions.new(name); act.use_fake_user = True; arm.animation_data.action = act
    last = {}
    for t, pose in keys:
        f = t * FPS; pose = spread(pose)
        for b in BONES:
            pb = arm.pose.bones[b]; q = turn(pose.get(b, (0, 0, 0)))
            if b in last and last[b].dot(q) < 0: q.negate()
            last[b] = q.copy()
            pb.rotation_quaternion = q; pb.keyframe_insert("rotation_quaternion", frame=f)
        pb = arm.pose.bones["hips"]; pb.location = G(pose["loc"]); pb.keyframe_insert("location", frame=f)
    for fc in act.fcurves:
        for k in fc.keyframe_points: k.interpolation = 'BEZIER'; k.handle_left_type = k.handle_right_type = 'AUTO' if loop else 'AUTO_CLAMPED'
        if loop: fc.modifiers.new('CYCLES')
        fc.update()
    clips.append((name, secs, loop, act))
out.append(struct.pack("<I", len(clips)))
for name, secs, loop, act in clips:
    n = int(round(secs * FPS)) + 1
    out.append(struct.pack("<16sIfI", name.encode(), n, secs, int(loop)))
    curves = lambda b, path, k: [act.fcurves.find(f'pose.bones["{b}"].{path}', index=i) for i in range(k)]
    rot = {b: curves(b, "rotation_quaternion", 4) for b in BONES}; loc = curves("hips", "location", 3)
    prev = {}
    for i in range(n):
        L = [c.evaluate(i) for c in loc]; L = [L[0], L[2], -L[1]]
        row, pose = [], {}
        for b in BONES:
            q = Quaternion([c.evaluate(i) for c in rot[b]]); q.normalize()
            if b in prev and prev[b].dot(q) < 0: q.negate()
            prev[b] = q.copy(); g = Quaternion((q.w, q.x, q.z, -q.y)); pose[b] = g  # back to the game's axes
            row += [g.x, g.y, g.z, g.w]
        low = lowest(Vector(HEAD[0]) + Vector(L), pose)
        if name in GROUNDED or (name == "run" and low < 0): L[1] -= low  # feet on the floor, never through it
        out.append(struct.pack(f"<{3 + len(row)}f", *L, *row))

# --- your own hands: smooth curves through the keys, never overshooting
def curve(keys, loop, t):
    ts = [k[0] for k in keys]; i = max(0, min(len(keys) - 2, sum(1 for x in ts if x <= t) - 1)); row = []
    for c in range(len(keys[0][1])):
        v = [k[1][c] for k in keys]; d = [(v[j + 1] - v[j]) / (ts[j + 1] - ts[j]) for j in range(len(v) - 1)]
        def slope(j):
            a, b = (d[-1], d[0]) if j in (0, len(v) - 1) and loop else (0, 0) if j in (0, len(v) - 1) else (d[j - 1], d[j])
            return 0 if a * b <= 0 else 2 * a * b / (a + b)
        h = ts[i + 1] - ts[i]; s = max(0, min(1, (t - ts[i]) / h))
        row.append((2 * s ** 3 - 3 * s ** 2 + 1) * v[i] + (s ** 3 - 2 * s ** 2 + s) * h * slope(i) + (3 * s ** 2 - 2 * s ** 3) * v[i + 1] + (s ** 3 - s ** 2) * h * slope(i + 1))
    return row
out.append(struct.pack("<I", len(fight.FP)))
for name, (secs, loop, keys) in fight.FP.items():
    n = int(round(max(secs, .5) * FPS)) + 1
    out.append(struct.pack("<16sIfI", name.encode(), n, secs, int(loop)))
    for i in range(n): out.append(struct.pack("<15f", *curve(keys, loop, secs * i / (n - 1))))
data = b"".join(out)
open(os.path.join(here, "art.bin"), "wb").write(data)
print("wrote art.bin", len(data) // 1024, "KB,", len(clips), "clips,", len(fight.FP), "for your hands")

# --- leave the .blend nice to open: every fighter as one skin on the rig, only the first showing
for c in list(scene.collection.children):
    for ob in list(c.objects): bpy.data.objects.remove(ob)
for name, (bv, bf, bw) in baked.items():
    me = bpy.data.meshes.new(name); me.from_pydata(bv, [], bf)
    for p in me.polygons: p.use_smooth = True
    used = sorted({m for _, m in bw})
    for m in used: me.materials.append(body.material(m))
    for p in me.polygons: p.material_index = used.index(bw[p.vertices[0]][1])
    ob = bpy.data.objects.new(name, me); bpy.data.collections[name].objects.link(ob)
    groups = [ob.vertex_groups.new(name=b) for b in BONES]
    for i, (w, _) in enumerate(bw):
        for b, x in w: groups[b].add([i], x / 255, 'REPLACE')
    ob.modifiers.new("rig", 'ARMATURE').object = arm
    bpy.data.collections[name].hide_viewport = name not in ("fighter0", "glove0")
arm.animation_data.action = bpy.data.actions["idle"]; scene.frame_end = 50
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(here, "rewinders.blend"))
