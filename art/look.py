# Run with: blender --background --python look.py -- out.png
# Takes a picture of every fighter, to check the models without opening the game.
import bpy, sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
bpy.ops.wm.read_factory_settings(use_empty=True)
import fighters
from mathutils import Vector
fighters.everything()
out = sys.argv[sys.argv.index("--") + 1]
for i in range(10):
    for ob in bpy.data.collections[f"fighter{i}"].objects: ob.location.x += i * .95; ob.rotation_mode = ob.rotation_mode
    for ob in list(bpy.data.collections[f"glove{i % 4}"].objects) if i < 4 else []: ob.location.x += i * .95
sc = bpy.context.scene
sc.render.engine = 'BLENDER_WORKBENCH'; sc.display.shading.light = 'STUDIO'; sc.display.shading.color_type = 'MATERIAL'; sc.display.shading.show_cavity = True; sc.display.shading.cavity_type = 'BOTH'; sc.display.shading.show_shadows = True
sc.world = bpy.data.worlds.new("w"); sc.render.resolution_x = 3200; sc.render.resolution_y = 760
cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); sc.collection.objects.link(cam); sc.camera = cam
cam.data.type = 'ORTHO'; cam.data.ortho_scale = 9.5; cam.location = (4.3 + 2.2, 8, 1.6); cam.rotation_euler = (math.radians(85), 0, math.radians(165))
sc.render.filepath = out; bpy.ops.render.render(write_still=True)
