# Victory animations: what your fighter does on the results board and in the menus. Bought in the shop.
# Same pose language as moves.py: degrees per bone, x tips back (limbs swing forwards), y turns left, z leans left; "loc" moves the hips.
from moves import mix, flip, STAND

FRONT = dict(loc=(0, -.02, 0), hips=(0, 0, 0), chest=(-2, 0, 0), head=(2, 0, 0), armL=(4, 0, -10), foreL=(16, 0, 0), armR=(4, 0, 10), foreR=(16, 0, 0),
             thighL=(2, 0, -5), shinL=(-4, 0, 0), footL=(2, 0, 0), thighR=(2, 0, 5), shinR=(-4, 0, 0), footR=(2, 0, 0))
def F(**k): return mix(FRONT, k)
def loop(secs, *poses):  # evenly spaced, back to the first
    n = len(poses)
    return (secs, True, [(secs * i / n, p) for i, p in enumerate(poses)] + [(secs, poses[0])])
def held(secs, keys):  # (time, pose) keys that loop
    return (secs, True, keys + [(secs, keys[0][1])])

# 0. Cool: weight on one hip, one fist resting on it, a slow nod
cool_a = F(hips=(0, -14, 3), chest=(4, 4, -2), head=(6, 10, -4), armL=(8, 0, -20), foreL=(34, 0, 0), armR=(30, 30, 40), foreR=(110, 0, 0), thighL=(4, 0, -9), thighR=(-4, -14, 9))
cool = held(3, [(0, cool_a), (1.5, mix(cool_a, dict(chest=(8, 2, 0), head=(12, 6, -6), loc=(.01, -.035, 0)))), (2.1, mix(cool_a, dict(head=(-4, 8, -4))))])
# 1. Flex: both arms up and bent, squeezing twice
flex_a = F(loc=(0, -.06, 0), chest=(10, 0, 0), head=(-6, 0, 0), armL=(10, 0, -92), foreL=(0, 0, -100), armR=(10, 0, 92), foreR=(0, 0, 100), thighL=(14, 0, -14), shinL=(-20, 0, 0), thighR=(14, 0, 14), shinR=(-20, 0, 0))
flex_b = mix(flex_a, dict(loc=(0, -.09, 0), chest=(-4, 0, 0), head=(10, 0, 0), armL=(18, 0, -80), foreL=(0, 0, -122), armR=(18, 0, 80), foreR=(0, 0, 122)))
flex = held(1.6, [(0, flex_a), (.25, flex_b), (.5, flex_a), (.75, flex_b), (1.0, flex_a)])
# 2. Shadowbox: jab, jab, cross, a little bounce
SB = mix(STAND, dict(loc=(0, -.09, 0)))
sb_jab = mix(SB, dict(hips=(-4, -30, 0), chest=(-10, -14, 0), head=(10, 40, 0), armL=(92, 44, 0), foreL=(4, 0, 0)))
sb_cross = mix(SB, dict(hips=(-6, 18, 0), chest=(-12, 30, 0), head=(12, -40, 0), armR=(94, -52, 0), foreR=(4, 0, 0), thighR=(-30, 16, 8), footR=(-14, 0, 0)))
shadow = held(1.5, [(0, SB), (.12, sb_jab), (.27, SB), (.39, sb_jab), (.54, SB), (.7, sb_cross), (.95, SB), (1.2, mix(SB, dict(loc=(0, -.04, 0))))])
# 3. Clock check: looks at the wrist, taps it twice, shrugs. Out of time? Not you.
watch = F(chest=(-14, 10, 0), head=(26, 20, 0), armL=(70, 30, -10), foreL=(110, 0, 0), armR=(40, -20, 10), foreR=(100, 0, 0))
tap = mix(watch, dict(armR=(46, -26, 10), foreR=(108, 0, 0)))
shrug = F(chest=(4, 0, 0), head=(-4, 0, 8), armL=(10, 20, -36), foreL=(80, 0, 0), armR=(10, -20, 36), foreR=(80, 0, 0))
clock = held(3, [(0, watch), (.4, tap), (.55, watch), (.7, tap), (.85, watch), (1.6, shrug), (2.2, mix(shrug, dict(head=(2, 0, -8)))), (2.7, F())])
# 4. Bow: fist into open palm, a deep bow, back up straight
palm = F(armL=(56, 18, -4), foreL=(100, 0, 0), armR=(56, -18, 4), foreR=(100, 0, 0))
bow_down = mix(palm, dict(hips=(-24, 0, 0), chest=(-30, 0, 0), head=(-14, 0, 0), loc=(0, -.04, .04)))
bow = held(3, [(0, palm), (.6, bow_down), (1.3, bow_down), (1.9, palm), (2.6, palm)])
# 5. Taunt: one hand beckons, come on then
taunt_a = F(hips=(0, -20, 0), chest=(-4, 14, 0), head=(6, -10, -6), armL=(34, 0, -14), foreL=(110, 0, 0), armR=(70, -10, 20), foreR=(20, 0, 0))
taunt_b = mix(taunt_a, dict(foreR=(118, 0, 0), chest=(-2, 18, 0), head=(2, -12, 6)))
taunt = held(1.6, [(0, taunt_a), (.3, taunt_b), (.6, taunt_a), (.9, taunt_b), (1.25, taunt_a)])
# 6. Point: straight at you, then a thumb back at the chest
point_a = F(hips=(0, 14, 0), chest=(-6, -10, 0), head=(4, 0, 0), armR=(96, -6, 0), foreR=(2, 0, 0), armL=(10, 0, -16), foreL=(40, 0, 0))
thumb = F(chest=(6, 0, 0), head=(-6, 0, 0), armR=(40, -50, 20), foreR=(140, 0, 0), armL=(10, 0, -16), foreL=(40, 0, 0))
point = held(2.6, [(0, point_a), (.9, mix(point_a, dict(armR=(98, -8, 0)))), (1.3, thumb), (2.1, thumb)])
# 7. Two step: a side step and a swing of the arms, both ways
step_l = F(loc=(-.06, -.07, 0), hips=(0, 10, 6), chest=(0, -6, -8), head=(4, -10, 6), thighL=(10, 0, -16), shinL=(-24, 0, 0), thighR=(18, 0, 10), shinR=(-36, 0, 0),
           armL=(30, 0, -60), foreL=(60, 0, 0), armR=(60, 0, 30), foreR=(80, 0, 0))
mid = F(loc=(0, -.11, 0), thighL=(20, 0, -8), shinL=(-40, 0, 0), thighR=(20, 0, 8), shinR=(-40, 0, 0), armL=(50, 0, -20), foreL=(90, 0, 0), armR=(50, 0, 20), foreR=(90, 0, 0))
dance = loop(1.6, step_l, mid, flip(step_l), mid)
# 8. Champion: both fists to the sky, a hop each beat
champ_up = F(loc=(0, .08, 0), chest=(14, 0, 0), head=(-20, 0, 0), armL=(170, 0, -24), foreL=(18, 0, 0), armR=(170, 0, 24), foreR=(18, 0, 0), footL=(-30, 0, 0), footR=(-30, 0, 0), shinL=(-10, 0, 0), shinR=(-10, 0, 0))
champ_dip = mix(champ_up, dict(loc=(0, -.12, 0), thighL=(30, 0, -6), shinL=(-54, 0, 0), thighR=(30, 0, 6), shinR=(-54, 0, 0), footL=(20, 0, 0), footR=(20, 0, 0), armL=(156, 0, -34), armR=(156, 0, 34), foreL=(40, 0, 0), foreR=(40, 0, 0)))
champion = held(.9, [(0, champ_dip), (.25, champ_up), (.5, champ_up), (.7, champ_dip)])
# 9. Kneel: down on one knee, fist to the floor, breathing
kneel = F(loc=(0, -.45, 0), chest=(-26, 0, 0), head=(-10, 0, 0), thighL=(90, 0, -6), shinL=(-90, 0, 0), footL=(0, 0, 0), thighR=(-10, 0, 6), shinR=(-110, 0, 0), footR=(20, 0, 0),
          armR=(44, 0, 6), foreR=(10, 0, 0), armL=(30, 0, -20), foreL=(70, 0, 0))
still = held(3, [(0, kneel), (1.5, mix(kneel, dict(chest=(-22, 0, 0), head=(-4, 0, 0), loc=(0, -.43, 0))))])

VICTORIES = [cool, flex, shadow, clock, bow, taunt, point, dance, champion, still]
CLIPS = {f"win{i}": c for i, c in enumerate(VICTORIES)}
