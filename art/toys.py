# The toys, modelled in Blender. Positions are written the way the game sees them: x right, y up, z towards the back.
import bpy, math
from mathutils import Vector, Matrix

BONES = ["hips", "chest", "head", "key", "armL", "foreL", "armR", "foreR", "thighL", "shinL", "footL", "thighR", "shinR", "footR"]
PARENT = [-1, 0, 1, 1, 1, 4, 1, 6, 0, 8, 9, 0, 11, 12]
HEAD = [(0, .78, 0), (0, .92, 0), (0, 1.46, 0), (0, 1.15, .28), (-.31, 1.33, 0), (-.31, 1.05, 0), (.31, 1.33, 0), (.31, 1.05, 0),
        (-.13, .76, 0), (-.13, .42, 0), (-.13, .09, 0), (.13, .76, 0), (.13, .42, 0), (.13, .09, 0)]
# name: (red, green, blue, how the game paints it). Red of 2 means "the player's own colour".
def hexa(c):
    return [pow(((c >> s) & 255) / 255, 2.2) for s in (16, 8, 0)]
ENAMEL, TILE, WALL, WOOD, BRASSM, IRONM, GLOWM, STONE = range(8)
MATS = {"paint": ([2, 1, 0], ENAMEL), "dark": ([2, .5, 0], ENAMEL), "cream": (hexa(0xF3E7CF), ENAMEL), "skin": (hexa(0xF6DCC4), ENAMEL), "ink": (hexa(0x22201D), ENAMEL), "red": (hexa(0xD6402B), ENAMEL),
        "blush": (hexa(0xE88E7A), ENAMEL), "yellow": (hexa(0xE0AE3F), ENAMEL), "green": (hexa(0x4F7F5B), ENAMEL), "white": (hexa(0xFFFFFF), ENAMEL), "fur": (hexa(0x2A2622), WOOD), "oak": (hexa(0x8A5F38), WOOD),
        "brass": (hexa(0xC69A45), BRASSM), "steel": (hexa(0xA4ABB2), BRASSM), "iron": (hexa(0x50555B), IRONM), "glass": (hexa(0x9AD8E8), ENAMEL), "lamp": (hexa(0xFFC878), GLOWM), "blue": (hexa(0x2B5C8A), ENAMEL)}

def G(p):  # game space to Blender space
    return Vector((p[0], -p[2], p[1]))
def material(name):
    m = bpy.data.materials.get(name)
    if not m:
        m = bpy.data.materials.new(name)
        c, kind = MATS[name]
        col = (0.15, 0.35, 0.7) if c[0] > 1.5 else c
        m.diffuse_color = (*col, 1)
        m.use_nodes = True
        b = m.node_tree.nodes["Principled BSDF"]
        b.inputs["Base Color"].default_value = (*col, 1)
        b.inputs["Roughness"].default_value = 0.3
        b.inputs["Metallic"].default_value = 1 if kind == BRASSM else 0
    return m

class Toy:
    """Collects parts. Each part belongs to one bone, so the toy moves like jointed tin."""
    def __init__(self, name):
        self.name = name
        self.col = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(self.col)
        self.parts = []
    def add(self, ob, bone, mat, smooth=40):
        for c in list(ob.users_collection): c.objects.unlink(ob)
        self.col.objects.link(ob)
        ob.data.materials.clear(); ob.data.materials.append(material(mat))
        ob["bone"] = bone; ob["mat"] = mat; ob["smooth"] = smooth
        ob.name = f"{self.name}.{bone}.{mat}"
        self.parts.append(ob)
        return ob
    def _new(self, at, rot=(0, 0, 0)):
        ob = bpy.context.object
        ob.location = G(at)
        # turns are given about the game's axes
        ob.rotation_euler = (Matrix.Rotation(math.radians(rot[1]), 4, 'Z') @ Matrix.Rotation(math.radians(rot[0]), 4, 'X') @ Matrix.Rotation(math.radians(-rot[2]), 4, 'Y')).to_euler()
        return ob
    def ball(self, bone, mat, at, r, squash=(1, 1, 1), rot=(0, 0, 0), n=16):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=n, ring_count=max(8, n * 2 // 3), radius=1)
        ob = self._new(at, rot); ob.scale = (r * squash[0], r * squash[2], r * squash[1])
        return self.add(ob, bone, mat, 180)
    def box(self, bone, mat, at, half, rot=(0, 0, 0), bevel=0.02):
        bpy.ops.mesh.primitive_cube_add(size=2)
        ob = self._new(at, rot); ob.scale = (half[0], half[2], half[1])
        bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
        b = ob.modifiers.new("bevel", 'BEVEL'); b.width = min(bevel, min(half) * .9); b.segments = 3
        return self.add(ob, bone, mat, 50)
    def spin(self, bone, mat, at, outline, rot=(0, 0, 0), n=20, smooth=45, curve=0):
        """Turns an outline of (radius, height) pairs, listed top to bottom, on a lathe."""
        me = bpy.data.meshes.new("spin")
        pts = [(r, 0, y) for r, y in outline]
        me.from_pydata(pts, [(i, i + 1) for i in range(len(pts) - 1)], [])
        ob = bpy.data.objects.new("spin", me); bpy.context.scene.collection.objects.link(ob)
        bpy.context.view_layer.objects.active = ob
        if curve:
            s = ob.modifiers.new("round", 'SUBSURF'); s.levels = s.render_levels = curve
        w = ob.modifiers.new("spin", 'SCREW'); w.steps = w.render_steps = n; w.use_merge_vertices = True; w.merge_threshold = .0005; w.use_normal_calculate = True
        self._new(at, rot)
        return self.add(ob, bone, mat, smooth)
    def tube(self, bone, mat, at, r, length, rot=(0, 0, 0), r2=None, n=20, bevel=0.01):
        """Stands upright, centred."""
        bpy.ops.mesh.primitive_cone_add(vertices=n, radius1=r, radius2=r if r2 is None else r2, depth=length)
        ob = self._new(at, rot)
        if bevel:
            b = ob.modifiers.new("bevel", 'BEVEL'); b.width = min(bevel, r * .5); b.segments = 2; b.limit_method = 'ANGLE'
        return self.add(ob, bone, mat, 50)
    def ring(self, bone, mat, at, R, r, rot=(0, 0, 0), n=28):
        """Faces forwards, like a wheel seen from the front."""
        bpy.ops.mesh.primitive_torus_add(major_radius=R, minor_radius=r, major_segments=n, minor_segments=10)
        ob = self._new(at, (rot[0] + 90, rot[1], rot[2]))
        return self.add(ob, bone, mat, 180)
    def path(self, bone, mat, points, r, rot=(0, 0, 0)):
        """A smooth wire through some points."""
        cu = bpy.data.curves.new("path", 'CURVE'); cu.dimensions = '3D'; cu.bevel_depth = 1; cu.bevel_resolution = 4; cu.use_fill_caps = True; cu.resolution_u = 8
        sp = cu.splines.new('BEZIER'); sp.bezier_points.add(len(points) - 1)
        for b, (p, k) in zip(sp.bezier_points, points):
            b.co = G(p); b.radius = r * k; b.handle_left_type = b.handle_right_type = 'AUTO'
        ob = bpy.data.objects.new("path", cu); bpy.context.scene.collection.objects.link(ob)
        bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
        bpy.ops.object.convert(target='MESH')
        return self.add(bpy.context.object, bone, mat, 180)

# ------------------------------------------------------------------ what every fighter shares
def limbs(t, sleeve, trousers, boot="ink", cuff="brass", thin=1.0, hand="cream"):
    for s, L in ((-1, "L"), (1, "R")):
        x = s * .31
        t.ball("arm" + L, sleeve, (x, 1.33, 0), .105 * thin, n=22)
        t.spin("arm" + L, sleeve, (x, 1.33, 0), [(.085 * thin, 0), (.092 * thin, -.08), (.078 * thin, -.2), (.07 * thin, -.27)], smooth=180, curve=2)
        t.ball("fore" + L, "brass", (x, 1.05, 0), .068 * thin)
        t.spin("fore" + L, sleeve, (x, 1.05, 0), [(.055 * thin, 0), (.078 * thin, -.06), (.07 * thin, -.14), (.062 * thin, -.17)], smooth=180, curve=2)
        t.ring("fore" + L, cuff, (x, .87, 0), .066 * thin, .018, rot=(90, 0, 0))
        t.ball("fore" + L, hand, (x, .79, 0), .085, (1, 1.05, 1))
        x = s * .13
        t.ball("thigh" + L, trousers, (x, .76, 0), .115 * thin, n=22)
        t.spin("thigh" + L, trousers, (x, .76, 0), [(.1 * thin, 0), (.112 * thin, -.1), (.09 * thin, -.24), (.078 * thin, -.33)], smooth=180, curve=2)
        t.ball("shin" + L, "brass", (x, .42, 0), .075 * thin)
        t.spin("shin" + L, trousers, (x, .42, 0), [(.065 * thin, 0), (.09 * thin, -.07), (.078 * thin, -.17), (.066 * thin, -.27)], smooth=180, curve=2)
        t.ball("foot" + L, boot, (x, .085, .005), .082, (1, .95, 1.05))
        t.ball("foot" + L, boot, (x, .062, -.1), .088, (.98, .68, 1.25))
        t.box("foot" + L, "dark" if boot == "ink" else "ink", (x, .02, -.06), (.078, .018, .155), bevel=.016)
def face(t, look="eyes"):
    t.ball("head", "skin", (0, 1.63, 0), .205, (1, 1.02, .98), n=28)
    t.ball("head", "skin", (0, 1.61, -.205), .036, (1, .9, 1))
    for s in (-1, 1):
        t.ball("head", "white", (s * .078, 1.665, -.165), .05, (.85, 1.15, .6))
        t.ball("head", "ink", (s * .074, 1.665, -.192), .03, (.85, 1.2, .5))
        t.ball("head", "white", (s * .066, 1.68, -.207), .009)
        t.ball("head", "blush", (s * .13, 1.58, -.135), .042, (1, .8, .5))
    t.path("head", "ink", [((-.05, 1.53, -.175), .6), ((0, 1.515, -.19), 1), ((.05, 1.53, -.175), .6)], .009)
def buttons(t, zs, y0, dy, n):
    for i in range(n): t.ball("chest", "brass", (0, y0 + i * dy, -zs[i]), .03, (1, 1, .6))

# ------------------------------------------------------------------ the six
def conductor():
    t = Toy("fighter0")
    limbs(t, "paint", "dark")
    t.spin("hips", "dark", (0, .78, 0), [(.0, .1), (.2, .09), (.235, .0), (.18, -.09), (0, -.1)], smooth=180, curve=2)
    t.spin("chest", "paint", (0, 0, 0), [(.0, 1.475), (.13, 1.465), (.26, 1.41), (.295, 1.31), (.262, 1.12), (.25, 1.0), (.272, .88), (.345, .7), (.352, .675), (.335, .675), (.25, .86), (0, .9)], smooth=60, curve=2)
    t.ring("chest", "brass", (0, .985, 0), .256, .03, rot=(90, 0, 0))
    t.box("chest", "brass", (0, .985, -.28), (.045, .04, .015), bevel=.01)
    buttons(t, [.265, .283, .297, .28], 1.06, .09, 4)
    for s in (-1, 1):
        t.box("chest", "cream", (s * .075, 1.36, -.255), (.02, .07, .012), rot=(14, 0, s * 24), bevel=.008)
        t.spin("armL" if s < 0 else "armR", "brass", (s * .31, 1.39, 0), [(0, .055), (.08, .045), (.125, .01), (.12, -.005), (0, 0)], smooth=180, curve=1)
    t.ring("chest", "cream", (0, 1.455, 0), .14, .03, rot=(90, 0, 0))
    face(t)
    t.path("head", "ink", [((-.17, 1.6, -.15), .3), ((-.1, 1.565, -.205), 1.1), ((-.015, 1.585, -.225), .8)], .028)
    t.path("head", "ink", [((.17, 1.6, -.15), .3), ((.1, 1.565, -.205), 1.1), ((.015, 1.585, -.225), .8)], .028)
    t.spin("head", "dark", (0, 0, .01), [(0, 1.925), (.19, 1.92), (.265, 1.885), (.262, 1.865), (.218, 1.82), (.212, 1.74), (0, 1.74)], smooth=50, curve=1)
    t.ring("head", "brass", (0, 1.765, .01), .214, .016, rot=(90, 0, 0))
    t.ball("head", "ink", (0, 1.75, -.17), .16, (1, .12, .75), rot=(-12, 0, 0))
    t.ball("head", "brass", (0, 1.815, -.212), .035, (1, 1, .5))
def drummer():
    t = Toy("fighter1")
    limbs(t, "paint", "dark")
    t.ball("hips", "dark", (0, .78, 0), .23, (1, .62, .95))
    t.ball("chest", "paint", (0, 1.1, 0), .375, (1, 1.02, .98), n=32)
    for y, R in ((.9, .34), (1.3, .335)): t.ring("chest", "brass", (0, y, 0), R, .028, rot=(90, 0, 0))
    for i in range(10):
        a = i * math.tau / 10; b = a + math.tau / 20
        t.path("chest", "cream", [((math.sin(a) * .352, .915, -math.cos(a) * .35), 1), ((math.sin(b) * .39, 1.1, -math.cos(b) * .386), 1), ((math.sin(a + math.tau / 10) * .347, 1.285, -math.cos(a + math.tau / 10) * .345), 1)], .011)
    t.ring("chest", "cream", (0, 1.455, 0), .14, .035, rot=(90, 0, 0))
    face(t)
    t.spin("head", "fur", (0, 0, .01), [(0, 2.06), (.12, 2.05), (.2, 1.98), (.235, 1.87), (.225, 1.77), (.215, 1.74), (0, 1.74)], smooth=180, curve=2)
    t.path("head", "brass", [((-.2, 1.76, -.07), 1), ((-.12, 1.57, -.18), 1), ((0, 1.505, -.205), 1), ((.12, 1.57, -.18), 1), ((.2, 1.76, -.07), 1)], .013)
    t.spin("head", "red", (.2, 1.95, 0), [(0, .18), (.03, .15), (.045, .06), (.03, 0), (0, -.02)], rot=(0, 0, -12), smooth=180, curve=2)
def acrobat():
    t = Toy("fighter2")
    limbs(t, "paint", "cream", boot="red", thin=.84)
    t.spin("hips", "paint", (0, .78, 0), [(0, .12), (.13, .1), (.175, 0), (.14, -.09), (0, -.11)], smooth=180, curve=2)
    t.spin("chest", "paint", (0, 0, 0), [(0, 1.45), (.1, 1.445), (.2, 1.38), (.225, 1.28), (.16, 1.1), (.135, .99), (.16, .86), (0, .84)], smooth=180, curve=2)
    for i in range(12):
        a = i * math.tau / 12
        t.ball("chest", "cream", (math.sin(a) * .2, 1.455, math.cos(a) * .2), .062, (1, .55, 1))
    for y, z in ((1.12, .165), (1.22, .2), (1.32, .225)): t.ball("chest", "red", (0, y, -z), .042)
    for i in range(8):
        a = i * math.tau / 8
        t.spin("chest", "cream" if i % 2 else "yellow", (math.sin(a) * .17, .87, -math.cos(a) * .17), [(0, .05), (.055, 0), (.0, -.11)], smooth=60)
    face(t)
    t.spin("head", "paint", (0, 0, 0), [(0, 2.16), (.035, 2.08), (.1, 1.93), (.185, 1.79), (.2, 1.755), (0, 1.75)], rot=(0, 0, 0), smooth=180, curve=2)
    t.ring("head", "cream", (0, 1.76, 0), .19, .032, rot=(90, 0, 0))
    t.ball("head", "cream", (0, 2.18, 0), .06)
    for y in (1.86, 1.98): t.ball("head", "yellow", (0, y, -.135 + (y - 1.86) * .5), .032)
def knight():
    t = Toy("fighter3")
    limbs(t, "steel", "steel", boot="steel", cuff="paint", hand="steel")
    t.spin("hips", "paint", (0, .78, 0), [(0, .12), (.2, .1), (.26, -.02), (.29, -.12), (.27, -.13), (0, -.06)], smooth=60, curve=2)
    t.spin("chest", "steel", (0, 0, 0), [(0, 1.47), (.15, 1.465), (.29, 1.4), (.325, 1.27), (.29, 1.12), (.215, .98), (.24, .88), (0, .86)], smooth=60, curve=2)
    t.box("chest", "paint", (0, 1.23, -.3), (.1, .13, .02), rot=(-4, 0, 0), bevel=.03)
    t.box("chest", "brass", (0, 1.23, -.325), (.022, .1, .012), bevel=.008); t.box("chest", "brass", (0, 1.26, -.325), (.07, .02, .012), bevel=.008)
    for s in (-1, 1):
        L = "armL" if s < 0 else "armR"
        for k in range(3): t.spin(L, "steel" if k % 2 else "paint", (s * .33, 1.4 - k * .06, 0), [(0, .06), (.09, .045), (.145 - k * .012, 0), (.135 - k * .012, -.01), (0, 0)], rot=(0, 0, s * -14), smooth=60, curve=1)
    t.spin("head", "steel", (0, 0, 0), [(0, 1.93), (.1, 1.91), (.2, 1.82), (.232, 1.68), (.225, 1.52), (.19, 1.45), (.21, 1.42), (0, 1.42)], smooth=60, curve=2)
    t.box("head", "ink", (0, 1.69, -.205), (.15, .02, .04), bevel=.012)
    t.box("head", "brass", (0, 1.64, -.235), (.018, .15, .02), bevel=.012)
    for i in range(5): t.box("head", "ink", (-.08 + i * .04 if i != 2 else 9, 1.555, -.222), (.008, .045, .02), bevel=.006) if i != 2 else None
    t.path("head", "paint", [((0, 1.9, -.14), .6), ((0, 2.03, -.02), 1.3), ((0, 1.99, .15), 1.2), ((0, 1.83, .27), .8), ((0, 1.66, .3), .2)], .06)
def robot():
    t = Toy("fighter4")
    limbs(t, "steel", "steel", boot="paint", cuff="red", hand="iron")
    t.box("hips", "iron", (0, .78, 0), (.2, .08, .14), bevel=.04)
    t.box("chest", "paint", (0, 1.16, 0), (.29, .28, .2), bevel=.07)
    t.box("chest", "steel", (0, 1.2, -.2), (.2, .17, .02), bevel=.03)
    t.tube("chest", "cream", (-.08, 1.25, -.225), .085, .03, rot=(90, 0, 0)); t.ring("chest", "brass", (-.08, 1.25, -.24), .085, .014)
    t.box("chest", "red", (-.06, 1.275, -.246), (.007, .045, .005), rot=(0, 0, -35), bevel=.003)
    for i in range(3): t.ball("chest", ("red", "yellow", "green")[i], (.1, 1.32 - i * .075, -.225), .03)
    for i in range(4): t.box("chest", "iron", (-.12 + i * .08, 1.08, -.222), (.026, .012, .008), bevel=.005)
    t.tube("chest", "iron", (0, 1.46, 0), .09, .06)
    t.box("head", "paint", (0, 1.67, 0), (.215, .17, .185), bevel=.06)
    t.box("head", "ink", (0, 1.69, -.175), (.175, .075, .02), bevel=.03)
    for s in (-1, 1):
        t.ball("head", "lamp", (s * .085, 1.69, -.185), .045, (1, 1, .5))
        t.tube("head", "brass", (s * .23, 1.68, 0), .07, .05, rot=(0, 0, 90)); t.ball("head", "red", (s * .26, 1.68, 0), .04)
    for i in range(5): t.box("head", "ink", (-.1 + i * .05, 1.575, -.186), (.016, .022, .01), bevel=.005)
    t.tube("head", "brass", (0, 1.9, 0), .014, .14); t.ball("head", "red", (0, 1.99, 0), .045)
    for s in (-1, 1): t.ball("armL" if s < 0 else "armR", "paint", (s * .32, 1.35, 0), .13)
def diver():
    t = Toy("fighter5")
    limbs(t, "paint", "paint", boot="iron", cuff="brass", hand="dark", thin=1.12)
    t.ball("hips", "paint", (0, .78, 0), .235, (1, .68, .95))
    t.ball("chest", "paint", (0, 1.12, 0), .325, (1, 1.08, .92), n=28)
    t.ring("chest", "oak", (0, .95, 0), .29, .035, rot=(90, 0, 0)); t.box("chest", "brass", (0, .95, -.31), (.055, .045, .02), bevel=.012)
    t.spin("chest", "brass", (0, 0, 0), [(0, 1.47), (.19, 1.465), (.24, 1.43), (.325, 1.36), (.335, 1.32), (.31, 1.315), (0, 1.4)], smooth=60, curve=1)
    for i in range(8):
        a = i * math.tau / 8; t.ball("chest", "steel", (math.sin(a) * .29, 1.385, math.cos(a) * .29), .022)
    t.ball("head", "brass", (0, 1.69, 0), .265, n=32)
    t.ring("head", "brass", (0, 1.475, 0), .2, .04, rot=(90, 0, 0))
    for a in (0, 80, -80):
        r = math.radians(a); c, s = math.cos(r), math.sin(r)
        t.ball("head", "glass", (-s * .2, 1.69, -c * .2), .13, (1, 1, .55), rot=(0, a, 0))
        t.ring("head", "brass", (-s * .235, 1.69, -c * .235), .13, .028, rot=(0, a, 0))
        for k in (-1, 0, 1): t.box("head", "brass", (-s * .275 + c * k * .07, 1.69, -c * .275 - s * k * .07), (.008, .12, .008), rot=(0, a, 0), bevel=.005)
    t.tube("head", "brass", (0, 1.97, 0), .05, .06); t.ring("head", "red", (0, 2.02, 0), .05, .014)
    for s in (-1, 1): t.path("chest", "ink", [((s * .1, 1.6, .24), 1), ((s * .2, 1.5, .34), 1), ((s * .18, 1.25, .32), 1)], .028)

# ------------------------------------------------------------------ what they wear and carry
def wind_up_key():
    t = Toy("key")
    t.tube("key", "brass", (0, 0, .1), .042, .26, rot=(90, 0, 0)); t.ring("key", "brass", (0, 0, .02), .055, .02)
    for s in (-1, 1):
        t.path("key", "brass", [((0, 0, .26), 1.1), ((s * .13, .1, .28), 1), ((s * .27, .06, .29), 1), ((s * .27, -.06, .29), 1), ((s * .13, -.1, .28), 1), ((0, 0, .26), 1.1)], .036)
    t.ball("key", "brass", (0, 0, .265), .06, (1, 1, .7))
def gloves():
    t = Toy("glove0")  # a boxing glove, pointing down
    t.spin("g", "cream", (0, 0, 0), [(.085, .02), (.1, 0), (.105, -.08), (.095, -.1)], smooth=60, curve=1)
    t.ball("g", "red", (0, -.215, 0), .165, (1, 1.02, 1.05), n=28); t.ball("g", "red", (0, -.3, -.04), .13, (1.1, .8, 1), n=24)
    t.ball("g", "red", (.0, -.17, -.145), .075, (.95, 1.35, .95), rot=(20, 0, 0)); t.ring("g", "white", (0, -.095, 0), .104, .02, rot=(90, 0, 0))
    for i in range(3): t.box("g", "white", (0, -.02 - i * .03, -.108), (.035, .006, .006), bevel=.004)
    t = Toy("glove1")  # a cymbal
    t.ball("g", "red", (0, -.02, 0), .085, (1, .8, 1)); t.ring("g", "oak", (0, .01, 0), .07, .02, rot=(90, 0, 0))
    t.spin("g", "brass", (0, 0, 0), [(0, -.05), (.07, -.055), (.1, -.1), (.2, -.135), (.295, -.16), (.297, -.172), (.2, -.155), (.1, -.125), (.06, -.09), (0, -.085)], smooth=70, curve=1, n=40)
    for R, y in ((.16, -.128), (.22, -.146), (.27, -.158)): t.ring("g", "brass", (0, y, 0), R, .006, rot=(90, 0, 0), n=40)
    t = Toy("glove2")  # a mallet
    t.spin("g", "oak", (0, 0, 0), [(.045, .06), (.04, 0), (.036, -.1), (.04, -.18)], smooth=180, curve=1)
    t.spin("g", "oak", (0, -.28, 0), [(0, .2), (.12, .2), (.15, .17), (.158, .0), (.15, -.17), (.12, -.2), (0, -.2)], rot=(90, 0, 0), smooth=50, curve=1)
    for z in (-.17, .17): t.spin("g", "red", (0, -.28, z), [(.0, .045), (.14, .045), (.168, .03), (.168, -.03), (.14, -.045), (0, -.045)], rot=(90, 0, 0), smooth=50, curve=1)
    for z in (-.1, .1): t.ring("g", "brass", (0, -.28, z), .157, .014)
    t = Toy("glove3")  # pincers
    t.ball("g", "green", (0, -.03, 0), .1, (1, .9, 1)); t.ring("g", "brass", (0, -.06, 0), .095, .022, rot=(90, 0, 0))
    for s in (-1, 1):
        t.path("g", "brass", [((s * .04, -.08, 0), 1.2), ((s * .135, -.17, 0), 1.25), ((s * .14, -.28, 0), 1), ((s * .05, -.39, 0), .35)], .04)
        for i in range(3): t.spin("g", "steel", (s * (.108 - i * .014), -.22 - i * .05, 0), [(0, .03), (.02, 0), (0, -.005)], rot=(0, 0, s * 95), n=8)
    t.ball("g", "steel", (0, -.1, -.06), .035); t.ball("g", "steel", (0, -.1, .06), .035)

def everything():
    for f in (conductor, drummer, acrobat, knight, robot, diver, wind_up_key, gloves): f()
