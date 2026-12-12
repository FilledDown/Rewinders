# The fighters and their weapons.
import math
from body import *

ARMS = "chest,clavL,clavR,armL,armR,foreL,foreR"
TORSO = "hips,belly,chest,neck,clavL,clavR"
LEGS = "hips,belly,thighL,thighR,shinL,shinR,footL,footR"
SIDES = ((-1, "L"), (1, "R"))

# ------------------------------------------------------------------ the body under the clothes
def torso(t, mat, k=1, waist=1, bones=TORSO, hem=.97):
    t.soft(bones, mat, [[(0, hem, 0, .128 * k, .098 * k), (0, 1.08, -.002, .112 * k * waist, .088 * k * waist), (0, 1.18, -.004, .132 * k, .100 * k), (0, 1.30, -.004, .160 * k, .118 * k), (0, 1.40, .004, .150 * k, .105 * k), (0, 1.455, .006, .085 * k, .075)],
        [(-.07 * k, 1.335, -.052 * k, .078 * k, .062 * k), (-.075 * k, 1.30, -.05 * k, .07 * k, .055 * k)], [(.07 * k, 1.335, -.052 * k, .078 * k, .062 * k), (.075 * k, 1.30, -.05 * k, .07 * k, .055 * k)],
        [(-.03, 1.485, .015, .05), (-.11 * k, 1.452, .01, .056 * k), (-.17 * k, 1.425, 0, .062 * k)], [(.03, 1.485, .015, .05), (.11 * k, 1.452, .01, .056 * k), (.17 * k, 1.425, 0, .062 * k)],
        [(-.10 * k, 1.36, .045, .075 * k), (-.07 * k, 1.22, .04, .06 * k)], [(.10 * k, 1.36, .045, .075 * k), (.07 * k, 1.22, .04, .06 * k)]])
def sleeves(t, mat, k=1, end=.925, flare=1):
    for s, L in SIDES:
        x = s * .185
        pts = [(x * .97, 1.425, 0, .078 * k, .08 * k), (x, 1.36, 0, .07 * k, .074 * k), (x, 1.27, -.004, .062 * k, .064 * k), (x, 1.18, 0, .055 * k), (x, 1.13, .004, .053 * k, .055 * k), (x, 1.06, -.002, .055 * k, .056 * k), (x, .99, 0, .048 * k * flare), (x, .925, 0, .040 * k * flare)]
        pts = [p for p in pts if p[1] >= end - .001]
        t.soft(f"clav{L},arm{L},fore{L}", mat, [pts], voxel=.0095, smooth=6)
def bare_arms(t, mat, k=1, end=.91):
    for s, L in SIDES:
        x = s * .185
        t.soft(f"clav{L},arm{L},fore{L}", mat, [[(x, 1.42, 0, .066 * k), (x, 1.33, 0, .052 * k), (x, 1.22, 0, .047 * k), (x, 1.14, 0, .044 * k), (x, 1.08, 0, .049 * k), (x, 1.0, 0, .042 * k), (x, end, 0, .033 * k)],
            [(x, 1.31, -.026, .036 * k), (x, 1.23, -.026, .037 * k)], [(x, 1.33, .028, .034 * k), (x, 1.24, .026, .032 * k)], [(x + s * .022, 1.40, 0, .052 * k), (x + s * .02, 1.34, 0, .044 * k)], [(x + s * .016, 1.1, 0, .036 * k), (x + s * .012, 1.04, 0, .03 * k)]], voxel=.008, smooth=5)
def hands(t, mat, k=1.12):
    for s, L in SIDES:
        x = s * .185; z = lambda v: v * k
        st = [[(x, .90, 0, .028 * k, .032 * k), (x, .85, 0, .023 * k, .043 * k), (x, .805, 0, .020 * k, .046 * k)]]
        for f, long in ((-.037, .97), (-.012, 1.03), (.012, 1), (.035, .9)): st.append([(x, .805, z(f), .0135 * k), (x, .757, z(f), .013 * k), (x, .757 - .046 * long, z(f), .0115 * k)])
        st.append([(x, .868, z(-.036), .018 * k), (x - s * .014, .826, z(-.058), .016 * k), (x - s * .032, .79, z(-.056), .0135 * k)])
        t.soft(f"fore{L},hand{L},knuc{L},tip{L}", mat, st, voxel=.0045, smooth=4, keep=.3)
def trousers(t, mat, k=1, baggy=1, cuff=1, end=.16):
    st = [[(0, 1.0, 0, .125 * k, .098 * k), (0, .95, .004, .132 * k, .108 * k), (0, .91, .006, .11 * k, .10 * k)]]
    for s in (-1, 1):
        x = s * .095
        st += [[(s * .07, .92, .006, .088 * k, .10 * k), (x, .84, 0, .088 * k * baggy, .094 * k * baggy), (x, .70, -.004, .076 * k * baggy, .082 * k * baggy), (x, .56, -.002, .064 * k * baggy, .068 * k * baggy), (x, .48, .002, .062 * k * baggy), (x, .38, .016, .064 * k * baggy, .068 * k * baggy), (x, .26, .012, .056 * k * baggy * cuff), (x, end, .008, .048 * k * baggy * cuff)],
               [(s * .075, .94, .06, .07 * k), (s * .08, .89, .055, .065 * k)]]
    t.soft(LEGS, mat, st)
def boots(t, mat, sole="sole", top=.24, k=1, trim=None):
    for s, L in SIDES:
        x = s * .095
        t.soft(f"shin{L},foot{L}", mat, [[(x, top, .012, .056 * k), (x, .16, .012, .052 * k), (x, .09, .015, .05 * k, .054 * k)], [(x, .07, .04, .045 * k, .04 * k, .05), (x, .062, -.02, .046 * k, .05 * k, .05), (x, .05, -.085, .046 * k, .045 * k, .042), (x, .045, -.135, .04 * k, .035 * k, .034)]], voxel=.008, smooth=5)
        t.soft(f"foot{L}", sole, [[(x, .02, .052, .047 * k, .035, .02), (x, .02, -.04, .05 * k, .04, .02), (x, .02, -.13, .046 * k, .04, .02)]], voxel=.008, smooth=3)
        if trim: t.box(f"foot{L}", trim, (x, .075, -.07), (.047 * k, .008, .03), rot=(14, 0, 0))
def neck_and_head(t, mat, k=1):
    t.soft("chest,neck,head", mat, [[(0, 1.44, .01, .06 * k), (0, 1.53, .006, .052 * k), (0, 1.58, 0, .055)], [(0, 1.675, .006, .088, .104, .112)], [(0, 1.60, -.03, .058, .06, .05), (0, 1.625, -.035, .065, .06, .06)]], voxel=.008, smooth=5)
def hood(t, mat, rim, deep=0):
    t.soft("chest,neck,head", mat, [[(0, 1.685, .03, .128, .128, .15)], [(0, 1.76, .07, .085, .09, .075), (0, 1.74, .12, .05, .05, .05)], [(0, 1.50, .05, .115, .085, .06), (0, 1.56, .055, .10, .09, .07)]])
    t.path("head", rim, [((0, 1.80, -.07 - deep), 1.1), ((-.075, 1.765, -.065 - deep), 1), ((-.108, 1.68, -.05 - deep * .8), 1), ((-.095, 1.585, -.035 - deep * .4), 1), ((-.05, 1.515, -.055), 1)], .024)
    t.path("head", rim, [((0, 1.80, -.07 - deep), 1.1), ((.075, 1.765, -.065 - deep), 1), ((.108, 1.68, -.05 - deep * .8), 1), ((.095, 1.585, -.035 - deep * .4), 1), ((.05, 1.515, -.055), 1)], .024)
    t.soft("chest,neck", rim, [[(-.10, 1.475, .02, .045), (-.05, 1.47, -.075, .042), (.05, 1.47, -.075, .042), (.10, 1.475, .02, .045), (.06, 1.49, .085, .045), (-.06, 1.49, .085, .045), (-.10, 1.475, .02, .045)]])
def straps(t, at, mat="strap", r=.013):
    for (bone, pts) in at: t.path(bone, mat, [(p, 1) for p in pts], r)
def belt(t, mat="strap", y=1.0, rx=.135, rz=.108):
    t.ring("hips", mat, (0, y, 0), rx, .018, rot=(90, 0, 0), squash=(1, rz / rx)); t.box("hips", "steel", (0, y, -rz - .008), (.028, .02, .01))
def pouches(t, xs, mat="strap"):
    for x in xs: t.box("hips", mat, (x, .965, -.07 if abs(x) < .1 else 0), (.022 if abs(x) > .1 else .03, .035, .035), bevel=.01)
def cloth(t, mat, x, w, length=1, ragged=False, z0=.10, thick=.012, y0=1.40):
    z = lambda v: z0 + (v - .10)
    st = [(x, y0, z(.10), w * .8, thick), (x, y0 - .18 * length, z(.135), w * .95, thick), (x * 1.1, y0 - .40 * length, z(.155), w, thick), (x * 1.2, y0 - .62 * length, z(.17), w * (.75 if ragged else 1), thick), (x * 1.3, y0 - .78 * length, z(.175), w * (.28 if ragged else .9), thick)]
    t.soft("chest,tailA,tailB,tailC", mat, [st], voxel=.009, smooth=3)

# ------------------------------------------------------------------ the six
def ash():  # hooded street fighter
    t = Model("fighter0")
    torso(t, "paint", 1.04); sleeves(t, "paint", 1.06, flare=1.1); hands(t, "rubber"); trousers(t, "charcoal", 1, 1.12, .92); boots(t, "black", trim="glow"); neck_and_head(t, "rubber")
    hood(t, "paint", "paintdark")
    t.ball("head", "visor", (0, 1.655, -.052), .082, (1, 1.2, .8))
    t.path("head", "glow", [((-.078, 1.682, -.072), .5), ((-.04, 1.676, -.108), 1), ((0, 1.672, -.118), 1.1), ((.04, 1.676, -.108), 1), ((.078, 1.682, -.072), .5)], .0095)
    t.soft("head", "black", [[(-.06, 1.60, -.075, .03), (0, 1.60, -.105, .036, .03, .036), (.06, 1.60, -.075, .03)]], voxel=.007, smooth=4)
    for s, L in SIDES:
        x = s * .185
        t.ring("arm" + L, "bone", (x, 1.285, 0), .0665, .006, rot=(90, 0, 0)); t.ring("arm" + L, "bone", (x, 1.255, 0), .0655, .006, rot=(90, 0, 0))
        t.ring("fore" + L, "paintdark", (x, .945, 0), .044, .013, rot=(90, 0, 0))
        t.box("shin" + L, "black", (s * .095, .48, -.066), (.045, .06, .016), bevel=.014)
    t.box("thighR", "strap", (.185, .74, 0), (.022, .06, .04)); belt(t)
    t.path("chest", "black", [((0, 1.44, -.10), 1), ((0, 1.33, -.128), 1), ((0, 1.18, -.104), 1), ((0, 1.02, -.106), 1)], .007)
    straps(t, [("chest", [(-.12, 1.45, -.05), (-.05, 1.33, -.126), (.06, 1.20, -.108), (.13, 1.10, -.03)])], r=.016); t.box("chest", "steel", (-.052, 1.335, -.137), (.018, .012, .006), rot=(0, 0, 45), bevel=.004)
    t.ring("hips", "paintdark", (0, .985, 0), .138, .022, rot=(90, 0, 0), squash=(1, .8))
def circuit():  # street racer
    t = Model("fighter1")
    torso(t, "black", 1.0, .96); sleeves(t, "black", .98); hands(t, "rubber"); trousers(t, "black", .97, 1.0); boots(t, "rubber", "rubber", top=.34, k=1.06); neck_and_head(t, "rubber")
    t.soft("head", "plate", [[(0, 1.70, .012, .118, .14, .122)], [(-.07, 1.605, -.04, .05), (-.04, 1.59, -.105, .042), (.04, 1.59, -.105, .042), (.07, 1.605, -.04, .05)], [(-.09, 1.65, 0, .04), (-.085, 1.60, .02, .045)], [(.09, 1.65, 0, .04), (.085, 1.60, .02, .045)]], smooth=10)
    t.ball("head", "visor", (0, 1.69, -.052), .104, (1, .56, .98), n=32)
    t.path("head", "glow", [((-.098, 1.652, -.062), .4), ((-.05, 1.642, -.128), 1), ((0, 1.64, -.147), 1), ((.05, 1.642, -.128), 1), ((.098, 1.652, -.062), .4)], .0075)
    for s in (-1, 1): t.plate("head", "black", [(-.1, -.012), (.1, -.004), (.06, .022), (-.1, .012)], .012, at=(s * .05, 1.80, .05), rot=(-18, 90, 0))
    for s, L in SIDES:
        x = s * .185
        t.soft("clav" + L + ",arm" + L, "plate", [[(x * 1.03, 1.45, 0, .07, .078, .05), (x * 1.08, 1.40, 0, .062, .074, .055)]], smooth=6)
        t.box("fore" + L, "plate", (x + s * .04, 1.06, 0), (.016, .07, .038), rot=(0, 0, s * 4), bevel=.014)
        for y in (1.33, 1.25): t.ring("arm" + L, "glow" if y < 1.3 else "charcoal", (x, y, 0), .064, .0055, rot=(90, 0, 0))
        t.box("shin" + L, "plate", (s * .095, .49, -.062), (.046, .055, .018), bevel=.018); t.box("shin" + L, "plate", (s * .095, .34, -.05), (.038, .075, .016), bevel=.014, taper=(1.15, 1))
        t.box("thigh" + L, "plate", (s * .165, .76, 0), (.012, .10, .045), rot=(0, 0, s * -4), bevel=.01)
        t.plate("chest", "plate", [(.01, 1.43), (.13, 1.41), (.145, 1.30), (.06, 1.22), (.01, 1.24)], .03, bevel=.012, at=(0, 0, -.125 + 0)) if s > 0 else t.plate("chest", "plate", [(-.01, 1.43), (-.01, 1.24), (-.06, 1.22), (-.145, 1.30), (-.13, 1.41)], .03, bevel=.012, at=(0, 0, -.125))
    t.box("chest", "glow", (0, 1.335, -.142), (.004, .085, .006), bevel=.002)
    t.soft("chest", "charcoal", [[(0, 1.40, .115, .075, .04, .04), (0, 1.25, .12, .085, .045, .05), (0, 1.15, .105, .06, .035, .04)]]); t.box("chest", "glow", (0, 1.28, .163), (.04, .006, .006), bevel=.003)
    belt(t, "rubber"); t.soft("neck,chest", "charcoal", [[(-.07, 1.485, 0, .03), (0, 1.48, -.07, .03), (.07, 1.485, 0, .03), (0, 1.495, .075, .03), (-.07, 1.485, 0, .03)]])
def oni():  # masked brawler
    t = Model("fighter2")
    torso(t, "skin", 1.03, .97); bare_arms(t, "skin", 1.08); hands(t, "skin"); neck_and_head(t, "skin"); trousers(t, "charcoal", 1.03, 1.28, 1.12, end=.2); boots(t, "bone", "rubber", top=.2, k=.94)
    # an open sleeveless coat
    for s, L in SIDES:
        t.soft(f"hips,belly,chest,clav{L}", "paint", [[(0, 1.42, .085, .08, .04), (0, 1.25, .10, .08, .035), (0, 1.08, .09, .08, .03), (0, .92, .105, .085, .028)], [(s * .13, 1.44, .01, .055, .075), (s * .135, 1.34, -.02, .06, .105), (s * .125, 1.22, -.015, .045, .10), (s * .115, 1.08, -.01, .04, .095), (s * .13, .95, -.01, .036, .10), (s * .145, .86, -.01, .03, .10)], [(s * .085, 1.43, .075, .07, .05), (s * .075, 1.28, .10, .075, .035), (s * .07, 1.1, .085, .07, .03), (s * .085, .9, .10, .07, .025)]], smooth=6)
        t.path("chest", "bone", [((s * .05, 1.48, -.02), 1), ((s * .085, 1.40, -.105), 1), ((s * .10, 1.28, -.118), 1), ((s * .098, 1.1, -.1), 1)], .017)
        x = s * .185
        for i in range(6): t.ring("fore" + L, "bone", (x, 1.04 - i * .024, 0), .046 - i * .0017, .012, rot=(90 + (6 if i % 2 else -6), 0, 0))
        t.path("head", "mask", [((s * .06, 1.755, -.075), 1.25), ((s * .095, 1.81, -.10), 1.05), ((s * .115, 1.88, -.085), .7), ((s * .105, 1.94, -.05), .12)], .024)
        t.path("head", "mask", [((s * .032, 1.59, -.112), 1), ((s * .042, 1.63, -.125), .7), ((s * .04, 1.66, -.12), .1)], .012)
        t.box("head", "glow", (s * .036, 1.685, -.108), (.02, .008, .006), rot=(0, s * -14, s * 22), bevel=.003); t.path("head", "black", [((s * .01, 1.70, -.12), 1), ((s * .04, 1.715, -.112), 1.3), ((s * .075, 1.74, -.08), .5)], .010)
    t.soft("head", "red", [[(0, 1.685, -.028, .088, .085, .09)], [(0, 1.61, -.045, .06, .06, .045)], [(0, 1.655, -.11, .022, .022, .022), (0, 1.69, -.10, .018, .02, .03)], [(-.05, 1.645, -.085, .03), (-.02, 1.63, -.098, .026)], [(.05, 1.645, -.085, .03), (.02, 1.63, -.098, .026)]], voxel=.007, smooth=4)
    t.box("head", "visor", (0, 1.60, -.104), (.034, .008, .008), bevel=.004)
    for x in (-.022, -.008, .008, .022): t.box("head", "mask", (x, 1.60, -.108), (.005, .007, .008), bevel=.002)
    t.soft("head,neck,chest", "hair", [[(0, 1.74, .04, .095, .085, .08)], [(0, 1.80, .06, .05), (0, 1.84, .10, .042), (0, 1.80, .16, .045), (0, 1.68, .19, .04), (0, 1.54, .19, .02)], [(-.06, 1.62, .06, .05), (-.07, 1.52, .085, .03)], [(.06, 1.62, .06, .05), (.07, 1.52, .085, .03)]])
    t.soft("hips,belly", "red", [[(0, 1.02, 0, .132, .102, .035), (0, 1.0, 0, .135, .106, .035)]], smooth=4); t.ball("hips", "gold", (0, 1.01, -.112), .03, (1, 1, .5))
    for i, x in enumerate((-.03, .03)): t.soft("hips,tailC", "red", [[(x, 1.0, -.105, .02, .012), (x * 1.6, .85, -.12, .024, .01), (x * 2, .70, -.115, .026, .008)]], smooth=3) if False else t.path("hips", "red", [((x, 1.0, -.11), 1), ((x * 1.5, .88, -.125), 1.1), ((x * 1.8, .77, -.12), .8)], .016)
def kitsune():  # fox
    t = Model("fighter3")
    torso(t, "black", .94, .9); sleeves(t, "paint", 1.02, flare=1.05); hands(t, "rubber", 1.08); trousers(t, "grey", .95, 1.02, .9); boots(t, "bone", "rubber", k=1.02, trim="paint"); neck_and_head(t, "black", .95)
    t.soft("belly,chest,clavL,clavR", "paint", [[(0, 1.20, 0, .142, .108, .05), (0, 1.30, -.002, .160, .124), (0, 1.40, .004, .150, .108), (0, 1.45, .006, .09, .08)], [(-.07, 1.335, -.052, .08, .064)], [(.07, 1.335, -.052, .08, .064)], [(-.11, 1.452, .01, .06), (-.17, 1.425, 0, .066)], [(.11, 1.452, .01, .06), (.17, 1.425, 0, .066)]])
    t.ring("belly", "bone", (0, 1.165, -.002), .136, .017, rot=(90, 0, 0), squash=(1, .78))
    t.soft("head", "mask", [[(0, 1.685, -.02, .092, .09, .095)], [(0, 1.63, -.06, .055, .06, .05), (0, 1.625, -.12, .034, .04, .03), (0, 1.622, -.155, .02, .02, .018)], [(-.06, 1.66, -.05, .042), (.06, 1.66, -.05, .042)]], voxel=.007, smooth=5)
    t.ball("head", "visor", (0, 1.632, -.172), .012, (1.2, .8, 1))
    for s in (-1, 1):
        t.plate("head", "mask", [(-.038, 0), (.038, 0), (.018, .085), (s * .02, .125), (-.018, .085)], .026, bevel=.01, at=(s * .058, 1.755, -.005), rot=(-6, 0, s * -14))
        t.plate("head", "glow", [(-.02, .01), (.02, .01), (s * .012, .085)], .01, bevel=.003, at=(s * .058, 1.758, -.0165), rot=(-6, 0, s * -14))
        t.box("head", "visor", (s * .04, 1.69, -.104), (.024, .009, .008), rot=(0, s * -22, s * 20), bevel=.005); t.box("head", "glow", (s * .04, 1.69, -.109), (.017, .004, .006), rot=(0, s * -22, s * 20), bevel=.002)
        for k in (0, 1): t.path("head", "red", [((s * .05, 1.645 - k * .018, -.094 + k * .004), 1), ((s * .078, 1.65 - k * .02, -.068), .8), ((s * .092, 1.66 - k * .02, -.03), .2)], .006)
    t.path("head", "red", [((0, 1.765, -.085), .4), ((0, 1.735, -.108), 1), ((0, 1.70, -.112), .3)], .011)
    t.soft("head,neck,chest,tailA,tailB,tailC", "hair", [[(0, 1.70, .035, .094, .09, .10)], [(0, 1.78, .075, .04), (0, 1.78, .13, .045), (0, 1.64, .17, .05), (0, 1.44, .17, .05), (0, 1.22, .19, .042), (0, 1.04, .2, .022)]])
    t.ring("head", "paint", (0, 1.775, .10), .042, .014, rot=(30, 0, 0))
    for s in (-1, 1): cloth(t, "paintdark", s * .06, .05, 1.0, z0=.115, y0=1.43)
    t.soft("chest,neck", "paintdark", [[(-.09, 1.475, .01, .04), (0, 1.465, -.085, .045), (.09, 1.475, .01, .04), (0, 1.48, .085, .045), (-.09, 1.475, .01, .04)]])
    for s, L in SIDES:
        x = s * .185
        t.ring("fore" + L, "bone", (x, .95, 0), .043, .014, rot=(90, 0, 0)); t.box("arm" + L, "bone", (x + s * .066, 1.33, 0), (.004, .035, .03), bevel=.003)
        t.box("thigh" + L, "paint", (s * .165, .76, 0), (.008, .10, .03), rot=(0, 0, s * -5), bevel=.006)
    belt(t, y=1.0, rx=.126, rz=.102); pouches(t, (-.15, .15))
def revenant():  # the one who keeps coming back
    t = Model("fighter4")
    torso(t, "rag", 1.0, .94); sleeves(t, "rag", .96); hands(t, "bone"); trousers(t, "black", .97, 1.08); boots(t, "strap", "rubber", top=.3, k=.98); neck_and_head(t, "rubber")
    hood(t, "paintdark", "rag", .03)
    t.soft("head", "mask", [[(0, 1.70, -.03, .082, .085, .085)], [(0, 1.635, -.065, .05, .05, .04)], [(-.055, 1.655, -.075, .026), (.055, 1.655, -.075, .026)], [(0, 1.60, -.075, .038, .04, .022)]], voxel=.006, smooth=3)
    for s in (-1, 1):
        t.ball("head", "visor", (s * .036, 1.685, -.098), .025, (1, .9, .55)); t.ball("head", "glow", (s * .036, 1.684, -.111), .010)
    t.plate("head", "visor", [(-.011, 0), (.011, 0), (0, .03)], .02, bevel=.003, at=(0, 1.635, -.108))
    for x in (-.028, -.014, 0, .014, .028): t.box("head", "visor", (x, 1.612, -.112 + abs(x) * .4), (.0018, .014, .006), bevel=.001)
    for i, y in enumerate((1.38, 1.325, 1.27, 1.215)):
        w = .12 - i * .008
        for s in (-1, 1): t.path("chest" if y > 1.23 else "belly", "bone", [((s * .012, y - .012, -.125 + i * .004), 1), ((s * w * .7, y, -.108 + i * .004), 1.1), ((s * w * 1.12, y + .022, -.035), .7)], .0105)
    t.path("chest", "bone", [((0, 1.41, -.105), 1), ((0, 1.32, -.130), 1), ((0, 1.21, -.112), .8)], .012); t.ball("chest", "glow", (0, 1.30, -.12), .024, (1, 1.2, .8))
    cloth(t, "paintdark", 0, .15, 1.15, True); cloth(t, "rag", -.11, .075, 1.3, True, .09); cloth(t, "rag", .11, .075, 1.2, True, .09)
    t.soft("chest,clavL,clavR,armL,armR", "paintdark", [[(-.19, 1.43, .02, .085, .09, .05), (-.08, 1.47, .06, .07, .06, .05), (.08, 1.47, .06, .07, .06, .05), (.19, 1.43, .02, .085, .09, .05)], [(-.2, 1.38, .02, .075, .08, .05)], [(.2, 1.38, .02, .075, .08, .05)]])
    for s, L in SIDES:
        x = s * .185
        for i in range(5): t.ring("fore" + L, "bone", (x, 1.02 - i * .026, 0), .049 - i * .0018, .011, rot=(90 + (8 if i % 2 else -8), 0, 0))
        t.ring("shin" + L, "bone", (s * .095, .40, .016), .068, .01, rot=(96, 0, 0)); t.ring("shin" + L, "bone", (s * .095, .37, .016), .067, .01, rot=(84, 0, 0))
    belt(t); straps(t, [("hips", [(-.13, 1.0, -.05), (-.02, .95, -.118), (.13, .96, -.05)])], r=.012)
def bulwark():  # heavy armour
    t = Model("fighter5")
    k = 1.1
    torso(t, "black", k, 1.04); sleeves(t, "black", 1.14); hands(t, "rubber", 1.2); trousers(t, "black", 1.06, 1.1); boots(t, "iron", "rubber", top=.3, k=1.18, trim="glow"); neck_and_head(t, "rubber", 1.2)
    t.soft("chest", "plate", [[(-.105, 1.40, -.05, .062, .07, .055), (0, 1.405, -.072, .07, .065, .05), (.105, 1.40, -.05, .062, .07, .055)], [(-.10, 1.33, -.058, .07, .068, .06), (0, 1.335, -.085, .08, .062, .06), (.10, 1.33, -.058, .07, .068, .06)], [(-.07, 1.265, -.058, .07, .06, .045), (0, 1.265, -.08, .07, .055, .045), (.07, 1.265, -.058, .07, .06, .045)]], smooth=5)
    t.soft("chest", "iron", [[(0, 1.38, .075, .14, .06, .09), (0, 1.24, .08, .115, .055, .08)]], smooth=5); t.ring("chest", "steel", (0, 1.345, -.152), .038, .012); t.ball("chest", "glow", (0, 1.345, -.148), .03, (1, 1, .5))
    for i, y in enumerate((1.20, 1.14, 1.08)): t.soft("belly", "iron", [[(-.075, y, -.07, .045, .04, .028), (0, y - .004, -.092, .05, .035, .028), (.075, y, -.07, .045, .04, .028)]], smooth=4)
    t.soft("head", "plate", [[(0, 1.70, .004, .112, .125, .115), (0, 1.63, 0, .108, .118, .085)], [(0, 1.60, -.07, .07, .06, .045)]], smooth=5)
    t.box("head", "visor", (0, 1.685, -.108), (.088, .020, .03), bevel=.01); t.box("head", "visor", (0, 1.62, -.118), (.015, .06, .02), bevel=.006); t.box("head", "glow", (0, 1.685, -.136), (.066, .006, .006), bevel=.003)
    t.box("head", "iron", (0, 1.775, 0), (.016, .05, .115), bevel=.012); t.ring("head", "iron", (0, 1.565, 0), .10, .022, rot=(90, 0, 0))
    for s, L in SIDES:
        x = s * .185
        t.soft("clav" + L + ",arm" + L, "plate", [[(x * 1.06, 1.465, 0, .098, .105, .07), (x * 1.16, 1.40, 0, .088, .10, .07)]], smooth=5); t.soft("clav" + L + ",arm" + L, "iron", [[(x * 1.2, 1.335, 0, .062, .082, .04)]], smooth=4)
        t.path("clav" + L, "glow", [((x * 1.1, 1.50, -.075), .5), ((x * 1.36, 1.46, -.06), 1), ((x * 1.5, 1.40, -.03), .4)], .008)
        t.soft("fore" + L, "plate", [[(x, 1.09, 0, .066, .068), (x, .97, 0, .054, .056)]], smooth=4); t.ring("fore" + L, "iron", (x, .95, 0), .056, .014, rot=(90, 0, 0))
        t.soft("thigh" + L, "plate", [[(s * .115, .84, -.02, .082, .088), (s * .11, .68, -.022, .07, .076)]], smooth=4)
        t.soft("shin" + L, "iron", [[(s * .095, .50, -.03, .062, .058, .05)]], smooth=3); t.soft("shin" + L, "plate", [[(s * .095, .41, -.01, .062, .06), (s * .095, .22, -.006, .058, .058)]], smooth=4)
        t.box("hips", "iron", (s * .14, .93, -.02), (.02, .075, .07), rot=(0, 0, s * 8), bevel=.015)
    t.ring("hips", "iron", (0, 1.01, 0), .146, .024, rot=(90, 0, 0), squash=(1, .8)); t.box("hips", "plate", (0, .93, -.115), (.05, .075, .016), rot=(-6, 0, 0), bevel=.014, taper=(1.3, 1))

def static():  # a television where the head should be
    t = Model("fighter6")
    torso(t, "charcoal", 1.0, .95); sleeves(t, "grey", .98); hands(t, "rubber"); trousers(t, "charcoal", .98, 1.0); boots(t, "iron", "rubber", top=.3, k=1.08, trim="glow")
    t.soft("chest,neck", "rubber", [[(0, 1.44, .01, .055), (0, 1.53, .006, .05)]])
    t.box("head", "plate", (0, 1.68, .01), (.135, .105, .115), bevel=.018)  # the set
    t.box("head", "visor", (0, 1.68, -.103), (.108, .082, .012), bevel=.01)  # the screen
    for s in (-1, 1): t.box("head", "glow", (s * .04, 1.70, -.117), (.018, .014, .004), bevel=.003)  # eyes on the screen
    t.box("head", "glow", (0, 1.645, -.117), (.045, .006, .004), bevel=.002)
    for k in range(5): t.box("head", "iron", (.135, 1.635 + k * .02, .03), (.006, .006, .06), bevel=.002)  # vents
    for s, a in ((-1, -24), (1, 18)): t.path("head", "steel", [((s * .04, 1.78, .03), 1), ((s * .08, 1.86, .04), .8), ((s * .11, 1.92, .045), .6)], .006); t.ball("head", "glow", (s * .11, 1.925, .045), .012)
    t.box("chest", "plate", (0, 1.33, -.12), (.11, .08, .02), bevel=.012); t.box("chest", "glow", (0, 1.33, -.141), (.07, .01, .004), bevel=.002)
    for k in range(3): t.box("chest", "glow", (-.06 + k * .06, 1.28, -.141), (.012, .012, .004), bevel=.002)
    t.box("chest", "iron", (0, 1.30, .125), (.10, .12, .035), bevel=.012)  # a battery on the back
    for s, L in SIDES:
        x = s * .185
        t.soft("clav" + L + ",arm" + L, "plate", [[(x * 1.04, 1.45, 0, .07, .075, .05), (x * 1.08, 1.40, 0, .062, .07, .055)]])
        t.box("fore" + L, "plate", (x, 1.02, 0), (.058, .09, .058), bevel=.012); t.ring("fore" + L, "glow", (x, .955, 0), .058, .006, rot=(90, 0, 0))
        t.box("thigh" + L, "plate", (s * .1, .75, -.07), (.06, .08, .016), bevel=.012); t.box("shin" + L, "plate", (s * .095, .40, -.06), (.05, .09, .016), bevel=.012)
    belt(t, "iron")
def ronin():  # wanderer under a wide straw hat
    t = Model("fighter7")
    torso(t, "paint", 1.0, .92); sleeves(t, "paint", 1.12, flare=1.35); hands(t, "strap"); trousers(t, "black", 1.05, 1.45, 1.3, end=.17); boots(t, "black", "sole", top=.18, k=.92); neck_and_head(t, "skin")
    t.spin("head", "gold", (0, 0, 0), [(.0, 1.885), (.05, 1.87), (.17, 1.80), (.27, 1.745), (.275, 1.73), (.0, 1.75)], n=8)  # the hat, eight-sided
    t.ring("head", "strap", (0, 1.74, 0), .098, .008, rot=(90, 0, 0))
    t.soft("head", "black", [[(0, 1.63, -.06, .07, .05, .045), (0, 1.60, -.085, .06, .03, .035)]], voxel=.007)  # a cloth over the mouth
    for s in (-1, 1): t.box("head", "visor", (s * .035, 1.68, -.088), (.018, .006, .004), bevel=.002)
    t.soft("chest,neck,tailA,tailB", "red", [[(-.09, 1.47, .02, .05), (0, 1.46, -.08, .055), (.09, 1.47, .02, .05), (0, 1.48, .085, .05), (-.09, 1.47, .02, .05)]])  # scarf
    cloth(t, "red", .05, .045, 1.25, True, .1, y0=1.46)
    t.soft("hips,belly", "paintdark", [[(0, 1.02, 0, .14, .11, .05)]])  # the sash
    t.path("hips", "black", [((-.15, 1.03, .02), 1), ((-.2, .95, -.05), 1), ((-.24, .80, -.14), 1)], .012)  # a scabbard at the hip
    t.box("hips", "gold", (-.152, 1.03, .03), (.018, .018, .018), bevel=.006)
    for s, L in SIDES:
        x = s * .185
        for i in range(4): t.ring("fore" + L, "bone", (x, .99 - i * .022, 0), .045, .009, rot=(90 + (6 if i % 2 else -6), 0, 0))
        t.box("shin" + L, "bone", (s * .095, .28, 0), (.06, .045, .06), bevel=.01)
def monarch():  # crowned, caped, and sure of it
    t = Model("fighter8")
    torso(t, "black", 1.02, .95); sleeves(t, "black", 1.0); hands(t, "gold", 1.1); trousers(t, "black", 1.0, 1.0); boots(t, "black", "gold", top=.32, k=1.04, trim="gold"); neck_and_head(t, "rubber")
    t.soft("head", "mask", [[(0, 1.68, -.02, .09, .095, .095)], [(0, 1.62, -.05, .06, .055, .05)]])  # a smooth porcelain mask
    for s in (-1, 1): t.box("head", "visor", (s * .036, 1.685, -.105), (.024, .008, .006), rot=(0, 0, s * -10), bevel=.003); t.box("head", "glow", (s * .036, 1.685, -.111), (.016, .003, .004), rot=(0, 0, s * -10), bevel=.001)
    t.ring("head", "gold", (0, 1.78, .0), .092, .016, rot=(90, 0, 0))
    for k in range(8):
        import math as _m
        a = k * _m.tau / 8; t.box("head", "gold", (_m.sin(a) * .1, 1.83, _m.cos(a) * .1), (.016, .04 if k % 2 == 0 else .026, .01), rot=(0, _m.degrees(a), 0), bevel=.005)
    t.ball("head", "red", (0, 1.83, -.1), .012)
    t.soft("chest,clavL,clavR,tailA,tailB,tailC", "paint", [[(-.2, 1.45, .06, .06, .03), (0, 1.47, .1, .1, .03), (.2, 1.45, .06, .06, .03)], [(-.2, 1.40, .12, .07, .02), (-.25, 1.0, .2, .1, .02), (-.3, .45, .22, .1, .02)], [(.2, 1.40, .12, .07, .02), (.25, 1.0, .2, .1, .02), (.3, .45, .22, .1, .02)], [(0, 1.38, .13, .12, .02), (0, .95, .21, .16, .02), (0, .42, .24, .18, .02)]])  # the cape
    t.soft("chest,clavL,clavR", "gold", [[(-.21, 1.47, .02, .05, .04), (-.1, 1.48, -.06, .04), (.1, 1.48, -.06, .04), (.21, 1.47, .02, .05, .04)]])  # a gold collar
    t.path("chest", "gold", [((0, 1.44, -.11), 1), ((0, 1.30, -.13), 1.3), ((0, 1.18, -.11), 1)], .01); t.box("chest", "red", (0, 1.31, -.138), (.022, .03, .008), rot=(0, 0, 45), bevel=.006)
    belt(t, "gold")
    for s, L in SIDES:
        x = s * .185
        t.soft("clav" + L + ",arm" + L, "gold", [[(x * 1.05, 1.46, 0, .072, .07, .055), (x * 1.1, 1.41, 0, .066, .066, .055)]])
        t.ring("fore" + L, "gold", (x, .95, 0), .046, .012, rot=(90, 0, 0))
def vandal():  # paints the town, then fights in it
    t = Model("fighter9")
    torso(t, "paint", 1.04, 1.0); sleeves(t, "paint", 1.08, flare=1.1); hands(t, "rubber"); trousers(t, "grey", 1.02, 1.18, .95); boots(t, "bone", "sole", top=.22, k=1.1, trim="paint"); neck_and_head(t, "rubber")
    t.soft("head", "black", [[(0, 1.72, .01, .1, .065, .105)], [(0, 1.69, -.1, .095, .012, .07)]], smooth=4)  # a cap with its peak forwards
    t.box("head", "paint", (0, 1.75, -.02), (.06, .012, .06), bevel=.006)
    t.soft("head", "iron", [[(0, 1.62, -.07, .075, .05, .05)]]); t.box("head", "visor", (0, 1.675, -.1), (.075, .022, .01), bevel=.008)  # gas mask and goggles
    for s in (-1, 1): t.spin("head", "steel", (s * .065, 1.60, -.105), [(.0, .03), (.03, .03), (.032, 0), (.0, 0)], rot=(90, s * 30, 0), n=8); t.ball("head", "glow", (s * .035, 1.676, -.112), .013)
    t.box("chest", "charcoal", (0, 1.28, .14), (.1, .14, .05), bevel=.02)  # backpack
    for s in (-1, 1):
        t.tube("chest", "steel", (s * .06, 1.45, .155), .025, .14); t.box("chest", "glow" if s > 0 else "red", (s * .06, 1.53, .155), (.012, .012, .012), bevel=.004)  # spray cans sticking out
        t.path("chest", "strap", [((s * .12, 1.45, -.05), 1), ((s * .13, 1.25, -.11), 1), ((s * .12, 1.15, -.05), 1)], .013)
    for k, (x, y, z, r) in enumerate([(.08, 1.25, -.13, .03), (-.05, 1.36, -.135, .02), (.12, .70, -.08, .025), (-.14, .5, -.07, .02)]): t.box("chest" if y > 1 else ("thighR" if x > 0 else "shinL"), ("glow", "red", "gold", "glow")[k], (x, y, z), (r, r * .8, .006), rot=(0, 0, k * 37), bevel=.004)  # paint splashes
    belt(t, "strap"); pouches(t, (-.15,))
    for s, L in SIDES: t.ring("fore" + L, "paintdark", (s * .185, .945, 0), .046, .014, rot=(90, 0, 0))

# ------------------------------------------------------------------ weapons, worn on both fists
def weapons():
    t = Model("glove0")  # pistons
    for s, L in SIDES:
        x = s * .185
        t.spin("fore" + L, "iron", (x, 0, 0), [(.055, 1.085), (.066, 1.075), (.064, .99), (.056, .925), (.048, .915)], curve=1)
        t.ring("fore" + L, "plate", (x, 1.06, 0), .066, .008, rot=(90, 0, 0)); t.ring("fore" + L, "glow", (x, .955, 0), .0605, .005, rot=(90, 0, 0))
        for z in (-.066, .066):
            t.tube("fore" + L, "steel", (x, 1.0, z), .019, .15); t.tube("fore" + L, "plate", (x, 1.07, z), .0215, .03)
            t.soft(f"hand{L},block{L}", "blade", [[(x, .935, z * .9, .010), (x, .80, z * .9, .010)]], voxel=.004, smooth=1, keep=.6)
        t.soft(f"hand{L}", "strap", [[(x, .905, 0, .042), (x, .855, 0, .040, .052)]], voxel=.007, smooth=3)
        t.box("block" + L, "steel", (x, .772, 0), (.052, .040, .078), bevel=.016); t.box("block" + L, "plate", (x, .80, 0), (.058, .014, .084), bevel=.01); t.box("block" + L, "iron", (x, .726, 0), (.044, .012, .068), bevel=.008)
        for z in (-.045, -.015, .015, .045): t.box("block" + L, "glow", (x, .716, z), (.030, .004, .006), bevel=.002)
    t = Model("glove1")  # sonics
    for s, L in SIDES:
        x = s * .185
        t.spin("fore" + L, "black", (x, 0, 0), [(.05, 1.09), (.062, 1.08), (.06, 1.0), (.054, .92), (.046, .91)])
        for i, y in enumerate((1.05, 1.0, .95)): t.ring("fore" + L, "glow", (x, y, 0), .0625 - i * .002, .005, rot=(90, 0, 0))
        t.soft("hand" + L, "rubber", [[(x, .90, 0, .042), (x, .85, 0, .040, .052)]], voxel=.007, smooth=3)
        t.spin("hand" + L, "plate", (x, 0, 0), [(.070, .835), (.100, .832), (.118, .812), (.122, .785), (.112, .765), (.094, .764), (.088, .785), (.088, .815), (.070, .835)], n=40, curve=1)
        t.ring("hand" + L, "glow", (x, .772, 0), .098, .009, rot=(90, 0, 0), n=32)
        for i in range(4): a = i * math.pi / 2 + .78; t.box("hand" + L, "steel", (x + math.sin(a) * .075, .85, math.cos(a) * .075), (.012, .035, .012), rot=(0, math.degrees(a), 0), bevel=.006)
    t = Model("glove2")  # anvils
    for s, L in SIDES:
        x = s * .185
        t.spin("fore" + L, "iron", (x, 0, 0), [(.052, 1.11), (.07, 1.1), (.072, 1.02), (.062, .93), (.05, .92)]); t.ring("fore" + L, "plate", (x, 1.085, 0), .07, .011, rot=(90, 0, 0))
        t.box("hand" + L, "iron", (x, .79, 0), (.080, .092, .100), bevel=.022); t.box("hand" + L, "steel", (x, .702, 0), (.072, .016, .092), bevel=.010)
        t.box("hand" + L, "plate", (x, .845, 0), (.087, .022, .107), bevel=.014); t.box("hand" + L, "glow", (x, .80, 0), (.0825, .006, .1025), bevel=.003)
        for dx in (-.045, .045):
            for dz in (-.06, 0, .06): t.ball("hand" + L, "iron", (x + dx, .685, dz), .012)
    t = Model("glove3")  # talons
    for s, L in SIDES:
        x = s * .185
        t.spin("fore" + L, "charcoal", (x, 0, 0), [(.05, 1.09), (.06, 1.08), (.056, 1.0), (.05, .93), (.044, .92)])
        t.box("fore" + L, "plate", (x + s * .046, 1.0, 0), (.016, .085, .038), rot=(0, 0, s * 4), bevel=.012); t.box("fore" + L, "glow", (x + s * .062, 1.0, 0), (.004, .055, .006), bevel=.002)
        t.soft("hand" + L, "rubber", [[(x, .90, 0, .038), (x, .85, 0, .036, .05)]], voxel=.007, smooth=3)
        t.box("hand" + L, "plate", (x + s * .032, .845, 0), (.014, .045, .058), bevel=.012)
        for i, z in enumerate((-.038, 0, .038)):
            out = x + s * .034
            t.path("hand" + L, "blade", [((out, .85, z), 1), ((out + s * .008, .76, z * 1.1), 1.25), ((out - s * .004, .67, z * 1.3), .9), ((out - s * .034, .585, z * 1.45), .08)], .0125)
            t.path("hand" + L, "glow", [((out + s * .013, .83, z), 1), ((out + s * .020, .76, z * 1.1), 1), ((out + s * .008, .69, z * 1.25), .2)], .0036)

def everything():
    for f in (ash, circuit, oni, kitsune, revenant, bulwark, static, ronin, monarch, vandal, weapons): f()
