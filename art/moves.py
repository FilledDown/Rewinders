# The animations. Each is a list of (time, pose); Blender smooths between them. A pose gives each bone's turn in degrees:
# x tips backwards (limbs: swings forwards), y turns left, z leans left. "loc" moves the hips. Anything left out is at rest.
MIRROR = {"armL": "armR", "foreL": "foreR", "thighL": "thighR", "shinL": "shinR", "footL": "footR"}
MIRROR.update({v: k for k, v in MIRROR.items()})
def flip(p):
    return {MIRROR.get(k, k): ((-v[0], v[1], v[2]) if k == "loc" else (v[0], -v[1], -v[2])) for k, v in p.items()}
def mix(*ps):
    o = {}
    for p in ps: o.update(p)
    return o
FISTS = dict(armL=(16, -16, -14), foreL=(84, 0, 0), armR=(12, 16, 14), foreR=(88, 0, 0))
STAND = mix(FISTS, dict(loc=(0, -.045, 0), hips=(0, -14, 0), chest=(-5, 8, 0), head=(3, 6, 0), thighL=(16, 0, -7), shinL=(-22, 0, 0), footL=(8, 0, 5), thighR=(-8, 0, 8), shinR=(-16, 0, 0), footR=(22, 0, -6)))
def stand(**k): return mix(STAND, k)

# Running: four poses for one step, mirrored for the other
CONTACT = dict(loc=(0, -.035, 0), hips=(-4, 12, 2), chest=(-12, -22, -2), head=(8, 9, 0), thighR=(50, 0, 2), shinR=(-14, 0, 0), footR=(14, 0, 0), thighL=(-30, 0, -2), shinL=(-58, 0, 0), footL=(-34, 0, 0), armR=(-48, 0, 14), foreR=(88, 0, 0), armL=(48, 0, -10), foreL=(102, 0, 0))
DOWN = dict(loc=(0, -.105, 0), hips=(-6, 8, 5), chest=(-15, -14, -5), head=(10, 5, 0), thighR=(36, 0, 2), shinR=(-52, 0, 0), footR=(10, 0, 0), thighL=(-12, 0, -2), shinL=(-88, 0, 0), footL=(-30, 0, 0), armR=(-34, 0, 14), foreR=(80, 0, 0), armL=(38, 0, -10), foreL=(96, 0, 0))
PASS = dict(loc=(0, -.03, 0), hips=(-5, 0, 2), chest=(-13, 0, -2), head=(8, 0, 0), thighR=(2, 0, 1), shinR=(-26, 0, 0), footR=(4, 0, 0), thighL=(34, 0, -2), shinL=(-102, 0, 0), footL=(-18, 0, 0), armR=(-4, 0, 13), foreR=(84, 0, 0), armL=(4, 0, -13), foreL=(88, 0, 0))
PUSH = dict(loc=(0, .06, 0), hips=(-4, -9, -2), chest=(-11, 17, 2), head=(7, -7, 0), thighR=(-28, 0, 1), shinR=(-14, 0, 0), footR=(-38, 0, 0), thighL=(68, 0, -2), shinL=(-76, 0, 0), footL=(6, 0, 0), armR=(34, 0, 11), foreR=(96, 0, 0), armL=(-36, 0, -14), foreL=(84, 0, 0))
RUN = [(0, CONTACT), (.1, DOWN), (.25, PASS), (.4, PUSH), (.5, flip(CONTACT)), (.6, flip(DOWN)), (.75, flip(PASS)), (.9, flip(PUSH)), (1, CONTACT)]
def soften(p, k, arms):  # a walk is a run with everything turned down
    return {b: tuple(x * (k if not b.startswith(("arm", "fore")) else arms) for x in v) for b, v in p.items()}
WALK = [(t, mix(soften(p, .52, .4), dict(foreL=(52, 0, 0), foreR=(52, 0, 0)))) for t, p in RUN]

FALL_A = dict(loc=(0, 0, 0), chest=(-8, 0, 3), head=(10, 0, 0), armL=(18, 0, -98), foreL=(28, 0, 0), armR=(30, 0, 86), foreR=(36, 0, 0), thighL=(44, 0, -8), shinL=(-58, 0, 0), footL=(-18, 0, 0), thighR=(-14, 0, 8), shinR=(-42, 0, 0), footR=(-30, 0, 0))
FALL_B = mix(FALL_A, dict(chest=(-6, 0, -3), armL=(34, 0, -82), armR=(14, 0, 104), thighL=(36, 0, -8), shinL=(-70, 0, 0), thighR=(-4, 0, 8), shinR=(-54, 0, 0)))
TUCK = dict(loc=(0, -.36, 0), chest=(-58, 0, 0), head=(-34, 0, 0), thighL=(118, 0, -6), shinL=(-128, 0, 0), thighR=(112, 0, 6), shinR=(-124, 0, 0), armL=(70, 0, 10), foreL=(95, 0, 0), armR=(70, 0, -10), foreR=(95, 0, 0))
SLIDE = dict(loc=(0, -.5, .1), hips=(22, 8, 0), chest=(16, -6, 4), head=(-26, 0, 0), thighR=(64, 0, 4), shinR=(-6, 0, 0), footR=(-14, 0, 0), thighL=(58, 0, -14), shinL=(-96, 0, 0), footL=(10, 0, 0), armL=(-58, 0, -34), foreL=(18, 0, 0), armR=(54, 0, 26), foreR=(70, 0, 0))
CLIMB = dict(loc=(0, 0, 0), chest=(6, 0, 4), head=(22, 0, 0), armL=(172, 0, 4), foreL=(12, 0, 0), armR=(112, 0, -4), foreR=(78, 0, 0), thighL=(18, 0, -6), shinL=(-34, 0, 0), footL=(-20, 0, 0), thighR=(88, 0, 8), shinR=(-96, 0, 0), footR=(20, 0, 0))
HANG = dict(loc=(0, 0, 0), chest=(8, 10, 5), head=(6, -8, 0), armL=(178, 0, 4), foreL=(4, 0, 0), armR=(26, 0, 34), foreR=(44, 0, 0), thighL=(26, 0, -5), shinL=(-40, 0, 0), thighR=(6, 0, 6), shinR=(-58, 0, 0), footL=(-26, 0, 0), footR=(-30, 0, 0))
GUARD = mix(STAND, dict(loc=(0, -.09, 0), chest=(-16, 4, 0), head=(12, 0, 0), armL=(66, -22, -2), foreL=(128, 0, 0), armR=(66, 22, 2), foreR=(128, 0, 0)))
DIZZY = dict(loc=(.03, -.07, 0), hips=(0, 0, 6), chest=(10, 8, 14), head=(-8, 0, 20), armL=(14, 0, -24), foreL=(18, 0, 0), armR=(-6, 0, 30), foreR=(26, 0, 0), thighL=(14, 0, -10), shinL=(-26, 0, 0), thighR=(8, 0, 10), shinR=(-30, 0, 0))
SPREAD = dict(loc=(0, .06, 0), hips=(14, 0, 0), chest=(16, 0, 0), head=(14, 0, 0), armL=(30, 0, -84), foreL=(14, 0, 0), armR=(30, 0, 84), foreR=(14, 0, 0), thighL=(-30, 0, -12), shinL=(-34, 0, 0), thighR=(-8, 0, 12), shinR=(-50, 0, 0), footL=(-30, 0, 0), footR=(-30, 0, 0))
WIND = stand(hips=(0, -22, 0), chest=(2, -46, -6), head=(0, 44, 0), armR=(-62, 0, 24), foreR=(104, 0, 0), armL=(74, -8, 0), foreL=(62, 0, 0), thighR=(-16, 0, 10), loc=(0, -.1, .04))

def jab(side):
    back = stand(chest=(-4, -14, 0), armL=(22, -14, -10), foreL=(112, 0, 0))
    out = stand(loc=(0, -.05, -.08), hips=(0, -24, 0), chest=(-12, -32, 0), head=(6, 44, 0), armL=(98, -2, 4), foreL=(2, 0, 0), armR=(44, 16, 4), foreR=(116, 0, 0))
    ks = [(0, back), (.1, out), (.15, out), (.34, STAND)]
    if side == "R":
        back = stand(chest=(-4, 24, 0), armR=(14, 14, 14), foreR=(116, 0, 0))
        out = stand(loc=(0, -.05, -.1), hips=(0, 24, 0), chest=(-12, 36, 0), head=(6, -48, 0), armR=(98, 2, -4), foreR=(2, 0, 0), armL=(48, -16, -4), foreL=(118, 0, 0), thighR=(-22, 0, 6), footR=(-6, 0, 0))
        ks = [(0, back), (.09, out), (.15, out), (.36, STAND)]
    return ks
CLIPS = {  # name: (seconds, does it loop, keys)
    "idle": (2.4, True, [(0, STAND), (1.2, stand(loc=(0, -.075, 0), chest=(-8, 8, 0), head=(6, 6, 0), armL=(20, -16, -14), armR=(17, 16, 14))), (2.4, STAND)]),
    "walk": (1, True, WALK), "run": (1, True, RUN),
    "jump": (.5, False, [(0, dict(loc=(0, -.16, 0), chest=(-24, 0, 0), thighL=(48, 0, -5), shinL=(-74, 0, 0), thighR=(44, 0, 5), shinR=(-70, 0, 0), armL=(-40, 0, -20), armR=(-40, 0, 20), foreL=(30, 0, 0), foreR=(30, 0, 0))),
        (.12, dict(loc=(0, .08, 0), chest=(4, 0, 0), head=(12, 0, 0), thighR=(72, 0, 4), shinR=(-92, 0, 0), thighL=(-14, 0, -4), shinL=(-12, 0, 0), footL=(-46, 0, 0), armL=(120, 0, -40), armR=(96, 0, 50), foreL=(30, 0, 0), foreR=(40, 0, 0))),
        (.5, FALL_A)]),
    "fall": (.9, True, [(0, FALL_A), (.45, FALL_B), (.9, FALL_A)]),
    "land": (.36, False, [(0, dict(loc=(0, -.3, 0), chest=(-38, 0, 0), head=(26, 0, 0), thighL=(74, 0, -10), shinL=(-112, 0, 0), footL=(36, 0, 0), thighR=(66, 0, 12), shinR=(-106, 0, 0), footR=(38, 0, 0), armL=(30, 0, -52), armR=(30, 0, 52), foreL=(30, 0, 0), foreR=(30, 0, 0))), (.36, STAND)]),
    "slide": (.5, True, [(0, SLIDE), (.25, mix(SLIDE, dict(loc=(0, -.48, .1), chest=(20, -6, 1), armL=(-50, 0, -40)))), (.5, SLIDE)]),
    "dash": (.4, False, [(0, dict(loc=(0, .02, 0), chest=(-30, 0, 0), armL=(40, 0, -30), armR=(40, 0, 30))), (.09, dict(loc=(0, -.04, 0), hips=(-40, 0, 0), chest=(-34, 0, 0), head=(52, 0, 0), armL=(-64, 0, -26), armR=(-64, 0, 26), foreL=(6, 0, 0), foreR=(6, 0, 0), thighL=(-12, 0, -4), shinL=(-24, 0, 0), thighR=(-30, 0, 4), shinR=(-12, 0, 0), footL=(-50, 0, 0), footR=(-50, 0, 0))), (.4, FALL_A)]),
    "roll": (.46, False, [(0, mix(TUCK, dict(hips=(-20, 0, 0)))), (.15, mix(TUCK, dict(hips=(-140, 0, 0)))), (.3, mix(TUCK, dict(hips=(-265, 0, 0)))), (.46, dict(loc=(0, -.1, 0), hips=(-360, 0, 0), chest=(-18, 0, 0), thighR=(50, 0, 0), shinR=(-50, 0, 0), thighL=(-12, 0, 0), shinL=(-50, 0, 0), armL=(30, 0, -10), armR=(-30, 0, 10), foreL=(70, 0, 0), foreR=(70, 0, 0)))]),
    "vault": (.36, False, [(0, dict(loc=(0, .02, 0), chest=(-28, 0, -8), armL=(62, 0, -10), thighR=(60, 0, 8), shinR=(-60, 0, 0), thighL=(-20, 0, 0))), (.12, dict(loc=(.06, .16, 0), hips=(-12, 0, 34), chest=(-14, 10, 12), head=(10, -10, -30), armL=(18, 0, -22), foreL=(4, 0, 0), armR=(40, 0, 76), foreR=(30, 0, 0), thighL=(84, 0, -24), shinL=(-64, 0, 0), thighR=(66, 0, -10), shinR=(-40, 0, 0))), (.36, mix(CONTACT, dict(loc=(0, -.06, 0))))]),
    "mantle": (.42, False, [(0, mix(CLIMB, dict(armL=(168, 0, 4), armR=(168, 0, -4), foreL=(10, 0, 0), foreR=(10, 0, 0)))), (.18, dict(loc=(0, 0, 0), chest=(-42, 0, 0), head=(30, 0, 0), armL=(40, 0, -18), armR=(40, 0, 18), foreL=(70, 0, 0), foreR=(70, 0, 0), thighR=(110, 0, 8), shinR=(-118, 0, 0), thighL=(8, 0, -4), shinL=(-40, 0, 0))), (.42, stand(loc=(0, -.1, 0)))]),
    "climb": (.44, True, [(0, CLIMB), (.22, flip(CLIMB)), (.44, CLIMB)]),
    "zip": (1.1, True, [(0, HANG), (.55, mix(HANG, dict(hips=(0, 0, -8), chest=(8, 16, -3), thighL=(14, 0, -5), thighR=(20, 0, 6)))), (1.1, HANG)]),
    "kickoff": (.36, False, [(0, dict(loc=(0, -.12, 0), chest=(-20, 0, 0), thighL=(-50, 0, -10), shinL=(-70, 0, 0), thighR=(70, 0, 6), shinR=(-90, 0, 0), armL=(-40, 0, -40), armR=(90, 0, 30), foreL=(20, 0, 0), foreR=(40, 0, 0))), (.1, dict(loc=(0, .05, 0), chest=(8, 0, 0), thighL=(-46, 0, -10), shinL=(-4, 0, 0), footL=(-46, 0, 0), thighR=(64, 0, 6), shinR=(-74, 0, 0), armL=(130, 0, -50), armR=(60, 0, 70), foreL=(10, 0, 0), foreR=(20, 0, 0))), (.36, FALL_A)]),
    "jabL": (.34, False, jab("L")), "jabR": (.36, False, jab("R")),
    "hook": (.5, False, [(0, stand(hips=(0, -30, 0), chest=(0, -50, -8), head=(0, 60, 0), armR=(78, 0, 84), foreR=(58, 0, 0), armL=(52, -14, 0), foreL=(110, 0, 0))), (.13, stand(loc=(0, -.07, -.1), hips=(0, 24, 0), chest=(-10, 48, 8), head=(4, -54, 0), armR=(92, 22, -14), foreR=(62, 0, 0), armL=(30, -14, -20), foreL=(112, 0, 0), thighR=(-24, 0, 8))), (.2, stand(loc=(0, -.07, -.1), hips=(0, 30, 0), chest=(-8, 58, 10), head=(4, -64, 0), armR=(88, 40, -20), foreR=(70, 0, 0))), (.5, STAND)]),
    "charge": (.5, True, [(0, WIND), (.25, mix(WIND, dict(chest=(4, -49, -7), armR=(-66, 0, 25)))), (.5, WIND)]),
    "smash": (.5, False, [(0, WIND), (.12, stand(loc=(0, -.1, -.2), hips=(-8, 34, 0), chest=(-26, 44, 4), head=(18, -60, 0), armR=(112, 4, -6), foreR=(0, 0, 0), armL=(-40, 0, -20), foreL=(60, 0, 0), thighL=(46, 0, -6), shinL=(-58, 0, 0), thighR=(-40, 0, 8), shinR=(-12, 0, 0), footR=(-26, 0, 0))), (.22, stand(loc=(0, -.12, -.22), hips=(-8, 36, 0), chest=(-28, 46, 4), head=(18, -62, 0), armR=(110, 4, -6), foreR=(2, 0, 0), armL=(-44, 0, -22), foreL=(60, 0, 0), thighL=(48, 0, -6), shinL=(-62, 0, 0), thighR=(-40, 0, 8), shinR=(-14, 0, 0), footR=(-26, 0, 0))), (.5, STAND)]),
    "kick": (.46, False, [(0, stand(chest=(-6, 0, 0), thighR=(96, 0, 4), shinR=(-124, 0, 0), footR=(20, 0, 0))), (.1, stand(loc=(0, .02, -.1), hips=(12, 0, 0), chest=(22, -10, 0), head=(-18, 0, 0), thighR=(102, 0, 2), shinR=(-4, 0, 0), footR=(26, 0, 0), thighL=(-8, 0, -4), shinL=(-12, 0, 0), armL=(-20, 0, -50), armR=(-20, 0, 50), foreL=(50, 0, 0), foreR=(50, 0, 0))), (.19, stand(loc=(0, .02, -.1), hips=(12, 0, 0), chest=(20, -10, 0), head=(-16, 0, 0), thighR=(98, 0, 2), shinR=(-8, 0, 0), footR=(26, 0, 0), thighL=(-8, 0, -4), shinL=(-12, 0, 0), armL=(-16, 0, -46), armR=(-16, 0, 46), foreL=(54, 0, 0), foreR=(54, 0, 0))), (.46, STAND)]),
    "block": (1.2, True, [(0, GUARD), (.6, mix(GUARD, dict(loc=(0, -.105, 0), armL=(69, -22, -2), armR=(63, 22, 2)))), (1.2, GUARD)]),
    "stun": (.9, True, [(0, DIZZY), (.45, flip(DIZZY)), (.9, DIZZY)]),
    "hit": (.32, False, [(0, dict(chest=(24, 22, 0), head=(26, 10, 0), armL=(10, 0, -34), armR=(-8, 0, 34), loc=(0, -.03, .06))), (.32, dict())]),
    "rewind": (.6, True, [(0, SPREAD), (.3, mix(SPREAD, dict(loc=(0, .1, 0), chest=(22, 0, 0), armL=(20, 0, -96), armR=(20, 0, 96)))), (.6, SPREAD)]),
    "dance": (1.0, True, [(0, dict(loc=(-.06, -.08, 0), hips=(0, 16, 8), chest=(0, -20, -14), head=(0, 4, 10), armL=(150, 0, -30), foreL=(40, 0, 0), armR=(30, 0, 40), foreR=(110, 0, 0), thighL=(20, 0, -10), shinL=(-40, 0, 0), thighR=(6, 0, 12), shinR=(-10, 0, 0))), (.25, dict(loc=(0, .05, 0), armL=(90, 0, -40), armR=(90, 0, 40), foreL=(90, 0, 0), foreR=(90, 0, 0))), (.5, flip(dict(loc=(-.06, -.08, 0), hips=(0, 16, 8), chest=(0, -20, -14), head=(0, 4, 10), armL=(150, 0, -30), foreL=(40, 0, 0), armR=(30, 0, 40), foreR=(110, 0, 0), thighL=(20, 0, -10), shinL=(-40, 0, 0), thighR=(6, 0, 12), shinR=(-10, 0, 0)))), (.75, dict(loc=(0, .05, 0), armL=(90, 0, -40), armR=(90, 0, 40), foreL=(90, 0, 0), foreR=(90, 0, 0))), (1.0, dict(loc=(-.06, -.08, 0), hips=(0, 16, 8), chest=(0, -20, -14), head=(0, 4, 10), armL=(150, 0, -30), foreL=(40, 0, 0), armR=(30, 0, 40), foreR=(110, 0, 0), thighL=(20, 0, -10), shinL=(-40, 0, 0), thighR=(6, 0, 12), shinR=(-10, 0, 0)))]),
}
