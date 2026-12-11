# Tools for building fighters in Blender. Positions are written the way the game sees them: x right, y up, z towards the back.
import bpy, math
from mathutils import Vector, Matrix

# The skeleton. code/rig.h must match this.
_L = [("clav", (-.04, 1.44, 0)), ("arm", (-.185, 1.42, 0)), ("fore", (-.185, 1.14, 0)), ("hand", (-.185, .89, 0)), ("knuc", (-.185, .80, 0)), ("tip", (-.185, .755, 0))]
_P = [-1, 0, 1, 2, 3]
BONES = ["hips", "belly", "chest", "neck", "head"]
HEAD = [(0, .96, 0), (0, 1.08, 0), (0, 1.24, 0), (0, 1.49, .01), (0, 1.57, 0)]
PARENT = [-1, 0, 1, 2, 3]
for s, side in ((1, "L"), (-1, "R")):
    for i, (n, p) in enumerate(_L):
        PARENT.append(2 if i == 0 else len(BONES) - 1); BONES.append(n + side); HEAD.append((p[0] * s, p[1], p[2]))
for s, side in ((1, "L"), (-1, "R")):
    for i, (n, p) in enumerate([("thigh", (-.095, .93, 0)), ("shin", (-.095, .50, 0)), ("foot", (-.095, .09, .02))]):
        PARENT.append(0 if i == 0 else len(BONES) - 1); BONES.append(n + side); HEAD.append((p[0] * s, p[1], p[2]))
for s, side in ((1, "L"), (-1, "R")):  # the part of a weapon that shoots out
    PARENT.append(BONES.index("hand" + side)); BONES.append("block" + side); HEAD.append((-.185 * s, .80, 0))
for n, p, up in (("tailA", (0, 1.40, .10), "chest"), ("tailB", (0, 1.18, .13), "tailA"), ("tailC", (0, .96, .15), "tailB")):  # cloth
    PARENT.append(BONES.index(up)); BONES.append(n); HEAD.append(p)
# Where each bone ends, for working out which skin follows it
END = {"hips": (0, .98, 0), "belly": (0, 1.22, 0), "chest": (0, 1.44, 0), "neck": (0, 1.56, 0), "head": (0, 1.78, 0), "tailC": (0, .66, .17)}
for s, side in ((1, "L"), (-1, "R")):
    x = -.185 * s
    END.update({"clav" + side: (x * .75, 1.43, 0), "arm" + side: (x, 1.15, 0), "fore" + side: (x, .90, 0), "hand" + side: (x, .81, 0), "knuc" + side: (x, .757, 0), "tip" + side: (x, .70, 0), "block" + side: (x, .72, 0),
                "thigh" + side: (-.095 * s, .51, 0), "shin" + side: (-.095 * s, .10, .015), "foot" + side: (-.095 * s, .03, -.15)})
END["tailA"] = (0, 1.19, .13); END["tailB"] = (0, .97, .15)

def hexa(c): return [pow(((c >> s) & 255) / 255, 2.2) for s in (16, 8, 0)]
ENAMEL, TILE, WALL, WOOD, BRASSM, IRONM, GLOWM, STONE, CLOTH, RUBBER, ARMOUR, SKIN = range(12)
# name: (colour, how the game paints it). Red of 2 means the player's own colour, times the green number.
MATS = {"paint": ([2, 1, 0], CLOTH), "paintdark": ([2, .34, 0], CLOTH), "plate": ([2, .9, 0], ARMOUR), "glow": ([2, 1, 0], GLOWM),
        "black": (hexa(0x1D1F24), CLOTH), "charcoal": (hexa(0x34373F), CLOTH), "grey": (hexa(0x656A74), CLOTH), "bone": (hexa(0xD9D3C6), CLOTH), "rag": (hexa(0x2A2B33), CLOTH),
        "rubber": (hexa(0x17181B), RUBBER), "strap": (hexa(0x2B2622), RUBBER), "visor": (hexa(0x0B0C10), RUBBER), "sole": (hexa(0xCFC9BC), RUBBER),
        "steel": (hexa(0x8B919B), ARMOUR), "iron": (hexa(0x3E434B), ARMOUR), "mask": (hexa(0xE6E0D3), ARMOUR), "blade": (hexa(0xC9CED6), BRASSM), "red": (hexa(0xB3222B), ARMOUR), "gold": (hexa(0xC8973A), BRASSM),
        "skin": (hexa(0xB9835F), SKIN), "skin2": (hexa(0x7A4F38), SKIN), "hair": (hexa(0x15130F), CLOTH)}

def G(p): return Vector((p[0], -p[2], p[1]))  # game space to Blender space
def lerp(a, b, t): return a + (b - a) * t
def material(name):
    m = bpy.data.materials.get(name)
    if not m:
        m = bpy.data.materials.new(name)
        c, kind = MATS[name]
        col = tuple(v * c[1] for v in (0.05, 0.2, 0.75)) if c[0] > 1.5 else c
        m.diffuse_color = (*col, 1); m.use_nodes = True
        b = m.node_tree.nodes["Principled BSDF"]
        b.inputs["Base Color"].default_value = (*col, 1); b.inputs["Roughness"].default_value = .35 if kind in (BRASSM, ARMOUR) else .8
    return m
_ico = None
def ico():
    global _ico
    if not _ico:
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=3, radius=1)
        ob = bpy.context.object
        _ico = ([tuple(v.co) for v in ob.data.vertices], [tuple(p.vertices) for p in ob.data.polygons])
        bpy.data.objects.remove(ob)
    return _ico

class Model:
    """Collects parts. Each part follows one bone, or is skin shared smoothly between several."""
    def __init__(self, name):
        self.name = name
        self.col = bpy.data.collections.new(name); bpy.context.scene.collection.children.link(self.col)
    def add(self, ob, bones, mat, smooth=40):
        for c in list(ob.users_collection): c.objects.unlink(ob)
        self.col.objects.link(ob)
        ob.data.materials.clear(); ob.data.materials.append(material(mat))
        ob["bones"] = bones; ob["mat"] = mat; ob["smooth"] = smooth; ob["model"] = self.name
        ob.name = f"{self.name}.{bones.split(',')[0]}.{mat}"
        return ob
    def _new(self, at, rot=(0, 0, 0)):
        ob = bpy.context.object
        ob.location = G(at)
        ob.rotation_euler = (Matrix.Rotation(math.radians(rot[1]), 4, 'Z') @ Matrix.Rotation(math.radians(rot[0]), 4, 'X') @ Matrix.Rotation(math.radians(-rot[2]), 4, 'Y')).to_euler()
        return ob
    # --- bodies and clothes. Strokes are lists of (x, y, z, half as wide[, half as deep[, half as tall]]), each built as a chunky
    # square-edged bar through those points. The skin still bends smoothly at the joints.
    def soft(self, bones, mat, strokes, **_):
        vs, fs = [], []
        for st in strokes:
            full = [tuple(p) + ((p[3],) if len(p) == 4 else ()) for p in st]
            full = [p if len(p) == 6 else p + ((p[3] + p[4]) / 2,) for p in full]
            pts = [Vector(p[:3]) for p in full]; rad = [Vector((p[3], p[5], p[4])) for p in full]
            span = pts[-1] - pts[0] if (pts[-1] - pts[0]).length > .01 else Vector((1, 0, 0))
            if len(pts) == 1: pts = [pts[0] - Vector((0, rad[0].y * .9, 0)), pts[0] + Vector((0, rad[0].y * .9, 0))]; rad = rad * 2; span = Vector((0, 1, 0)); grow = 0
            else: grow = .55
            upright = abs(span.y) > max(abs(span.x), abs(span.z))
            ref = Vector((1, 0, 0)) if upright else Vector((0, 1, 0))
            first = len(vs)
            for i, p in enumerate(pts):
                t = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
                u = ref - t * t.dot(ref); u = u.normalized() if u.length > .05 else Vector((0, 0, 1)); v = t.cross(u)
                wide = lambda d: math.sqrt(sum((d[k] * rad[i][k]) ** 2 for k in range(3)))
                end = -1 if i == 0 else 1 if i == len(pts) - 1 else 0
                c = p + t * (end * grow * wide(t)) if grow and len(pts) < 5 else p
                for su, sv in ((-1, -1), (1, -1), (1, 1), (-1, 1)): q = c + u * (su * wide(u) * .92) + v * (sv * wide(v) * .92); vs.append((q.x, -q.z, q.y))
            n = len(pts)
            for i in range(n - 1):
                o = first + i * 4
                for k in range(4): fs.append((o + k, o + (k + 1) % 4, o + 4 + (k + 1) % 4, o + 4 + k))
            fs += [(first + 3, first + 2, first + 1, first), tuple(first + (n - 1) * 4 + k for k in range(4))]
        me = bpy.data.meshes.new("block"); me.from_pydata(vs, [], fs)
        ob = bpy.data.objects.new("block", me); bpy.context.scene.collection.objects.link(ob)
        m = ob.modifiers.new("bevel", 'BEVEL'); m.width = .007; m.segments = 1; m.limit_method = 'ANGLE'
        return self.add(ob, bones, mat, 25)
    # --- hard things: armour, masks, straps
    def ball(self, bone, mat, at, r, squash=(1, 1, 1), rot=(0, 0, 0), n=16):
        bpy.ops.mesh.primitive_cube_add(size=1.72)
        ob = self._new(at, rot); ob.scale = (r * squash[0], r * squash[2], r * squash[1])
        return self.add(ob, bone, mat, 25)
    def box(self, bone, mat, at, half, rot=(0, 0, 0), bevel=.012, taper=None):
        bpy.ops.mesh.primitive_cube_add(size=2)
        ob = self._new(at, rot)
        if taper:  # how much narrower the top is, across and deep
            for v in ob.data.vertices:
                if v.co.z > 0: v.co.x *= taper[0]; v.co.y *= taper[1]
        ob.scale = (half[0], half[2], half[1])
        bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
        b = ob.modifiers.new("bevel", 'BEVEL'); b.width = min(bevel, min(half) * .9); b.segments = 1
        return self.add(ob, bone, mat, 40)
    def plate(self, bone, mat, points, thick, bevel=.008, at=(0, 0, 0), rot=(0, 0, 0), bend=0):
        """A flat shape seen from the front (x, y pairs), given some thickness."""
        me = bpy.data.meshes.new("plate")
        n = len(points)
        vs = [(x, -thick / 2, y) for x, y in points] + [(x, thick / 2, y) for x, y in points]
        me.from_pydata(vs, [], [tuple(range(n)), tuple(reversed(range(n, 2 * n)))] + [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)])
        ob = bpy.data.objects.new("plate", me); bpy.context.scene.collection.objects.link(ob)
        bpy.context.view_layer.objects.active = ob
        if bevel: b = ob.modifiers.new("bevel", 'BEVEL'); b.width = bevel; b.segments = 2
        self._new(at, rot)
        return self.add(ob, bone, mat, 35)
    def spin(self, bone, mat, at, outline, rot=(0, 0, 0), n=8, smooth=25, curve=0):
        """Turns an outline of (radius, height) pairs, listed top to bottom, on a lathe."""
        me = bpy.data.meshes.new("spin")
        me.from_pydata([(r, 0, y) for r, y in outline], [(i, i + 1) for i in range(len(outline) - 1)], [])
        ob = bpy.data.objects.new("spin", me); bpy.context.scene.collection.objects.link(ob)
        bpy.context.view_layer.objects.active = ob
        if curve: s = ob.modifiers.new("round", 'SUBSURF'); s.levels = s.render_levels = curve
        w = ob.modifiers.new("spin", 'SCREW'); w.steps = w.render_steps = min(n, 8); w.use_merge_vertices = True; w.merge_threshold = .0005; w.use_normal_calculate = True
        self._new(at, rot)
        return self.add(ob, bone, mat, smooth)
    def tube(self, bone, mat, at, r, length, rot=(0, 0, 0), r2=None, n=6, bevel=.006):
        bpy.ops.mesh.primitive_cone_add(vertices=n, radius1=r, radius2=r if r2 is None else r2, depth=length)
        ob = self._new(at, rot)
        if bevel: b = ob.modifiers.new("bevel", 'BEVEL'); b.width = min(bevel, r * .5); b.segments = 2; b.limit_method = 'ANGLE'
        return self.add(ob, bone, mat, 50)
    def ring(self, bone, mat, at, R, r, rot=(0, 0, 0), squash=(1, 1), n=24):
        """Faces forwards, like a wheel seen from the front."""
        square = n == 24  # straps and cuffs go round square limbs
        bpy.ops.mesh.primitive_torus_add(major_radius=R * 1.32 if square else R, minor_radius=r, major_segments=4 if square else 8, minor_segments=4)
        me = bpy.context.object.data
        if square: me.transform(Matrix.Rotation(math.radians(45), 4, 'Z'))
        ob = self._new(at, (rot[0] + 90, rot[1], rot[2])); ob.scale = (squash[0], squash[1], 1)
        return self.add(ob, bone, mat, 25)
    def path(self, bone, mat, points, r, flat=1):
        """A smooth wire through some points, each (place, how thick)."""
        cu = bpy.data.curves.new("path", 'CURVE'); cu.dimensions = '3D'; cu.bevel_depth = 1; cu.bevel_resolution = 0; cu.use_fill_caps = True; cu.resolution_u = 3
        sp = cu.splines.new('BEZIER'); sp.bezier_points.add(len(points) - 1)
        for b, (p, k) in zip(sp.bezier_points, points):
            b.co = G(p); b.radius = r * k; b.handle_left_type = b.handle_right_type = 'AUTO'
        ob = bpy.data.objects.new("path", cu); bpy.context.scene.collection.objects.link(ob)
        bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
        bpy.ops.object.convert(target='MESH')
        return self.add(bpy.context.object, bone, mat, 25)
