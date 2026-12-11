# Run with: blender --background --python build.py
# Builds every toy and animation, saves rewinders.blend to look at and change, and writes toys.bin, which goes inside the game.
import bpy, bmesh, sys, os, struct, math
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here)
import toys, moves
from toys import BONES, PARENT, HEAD, MATS, G
from mathutils import Quaternion, Vector
FPS = 60
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene; scene.render.fps = FPS
toys.everything()

# --- models: every part, gathered by toy and bone
deps = bpy.context.evaluated_depsgraph_get()
groups = {}
for ob in list(scene.objects):
    if "bone" in ob: groups.setdefault((ob.name.split(".")[0], ob["bone"]), []).append(ob)
mats = list(MATS)
out = [struct.pack("<4sI", b"RWT1", len(mats))]
for m in mats: out.append(struct.pack("<3fI", *MATS[m][0], MATS[m][1]))
def order(k): return (k[0], BONES.index(k[1]) if k[1] in BONES else 0)
out.append(struct.pack("<I", len(groups)))
total = 0
for key in sorted(groups, key=order):
    toy, bone = key
    origin = Vector(HEAD[BONES.index(bone)]) if toy.startswith("fighter") else Vector((0, 0, 0))
    verts = []
    for ob in groups[key]:
        me = bpy.data.meshes.new_from_object(ob.evaluated_get(deps))
        me.transform(ob.matrix_world)
        bm = bmesh.new(); bm.from_mesh(me)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.0004)
        bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=.0004)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bmesh.ops.triangulate(bm, faces=bm.faces)
        for f in bm.faces: f.smooth = True
        bm.to_mesh(me); bm.free()
        if ob["smooth"] < 180: me.set_sharp_from_angle(angle=math.radians(ob["smooth"]))
        mat = mats.index(ob["mat"])
        nor = me.corner_normals
        for tri in me.polygons:
            for li in tri.loop_indices:
                p = me.vertices[me.loops[li].vertex_index].co; n = nor[li].vector
                verts.append(struct.pack("<3h3bB", *[int(round(max(-3.9, min(3.9, c)) * 8192)) for c in (p.x - origin.x, p.z - origin.y, -p.y - origin.z)], *[int(round(c * 127)) for c in (n.x, n.z, -n.y)], mat))
        bpy.data.meshes.remove(me)
    out.append(struct.pack("<24sI", f"{toy}.{bone}".encode(), len(verts))); out.extend(verts)
    total += len(verts) // 3
print("triangles", total, "groups", len(groups))

# --- the skeleton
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
arm.animation_data_create()
clips = []
for name, (secs, loop, keys) in moves.CLIPS.items():
    act = bpy.data.actions.new(name); act.use_fake_user = True; arm.animation_data.action = act
    last = {}
    for t, pose in keys:
        f = t * FPS
        for b in BONES:
            pb = arm.pose.bones[b]
            q = turn(pose.get(b, (0, 0, 0)))
            if b in last and last[b].dot(q) < 0: q.negate()
            last[b] = q.copy()
            pb.rotation_quaternion = q; pb.keyframe_insert("rotation_quaternion", frame=f)
        pb = arm.pose.bones["hips"]; pb.location = G(pose.get("loc", (0, 0, 0))); pb.keyframe_insert("location", frame=f)
    for fc in act.fcurves:
        for k in fc.keyframe_points: k.interpolation = 'BEZIER'; k.handle_left_type = k.handle_right_type = 'AUTO_CLAMPED' if not loop else 'AUTO'
        if loop: fc.modifiers.new('CYCLES')
        fc.update()
    clips.append((name, secs, loop, act))
out.append(struct.pack("<I", len(clips)))
curves = lambda act, b, path, n: [act.fcurves.find(f'pose.bones["{b}"].{path}', index=i) for i in range(n)]
for name, secs, loop, act in clips:
    n = int(round(secs * FPS)) + 1
    out.append(struct.pack("<16sIfI", name.encode(), n, secs, int(loop)))
    rot = {b: curves(act, b, "rotation_quaternion", 4) for b in BONES}; loc = curves(act, "hips", "location", 3)
    prev = {}
    for i in range(n):
        L = [c.evaluate(i) for c in loc]
        row = [L[0], L[2], -L[1]]
        for b in BONES:
            q = Quaternion([c.evaluate(i) for c in rot[b]]); q.normalize()
            if b in prev and prev[b].dot(q) < 0: q.negate()
            prev[b] = q.copy()
            row += [q.x, q.z, -q.y, q.w]  # back to the game's axes
        out.append(struct.pack(f"<{len(row)}f", *row))
data = b"".join(out)
open(os.path.join(here, "toys.bin"), "wb").write(data)
print("wrote toys.bin", len(data) // 1024, "KB,", len(clips), "clips")

# --- leave the .blend nice to open: the conductor on the rig, the others hidden
for ob in list(scene.objects):
    if "bone" in ob and ob.name.startswith("fighter"):
        w = ob.matrix_world.copy(); ob.parent = arm; ob.parent_type = 'BONE'; ob.parent_bone = ob["bone"]
        bone = arm.data.bones[ob["bone"]]
        ob.matrix_parent_inverse = (arm.matrix_world @ bone.matrix_local @ __import__("mathutils").Matrix.Translation((0, bone.length, 0))).inverted()
        ob.matrix_basis = w
for c in scene.collection.children: c.hide_viewport = c.name != "fighter0"
arm.animation_data.action = bpy.data.actions["run"]; scene.frame_end = 60
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(here, "rewinders.blend"))
