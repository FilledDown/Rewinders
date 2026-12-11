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
GUARDED = dict(armL=(40, 6, -12), foreL=(98, 0, 0), armR=(26, -4, 14), foreR=(116, 0, 0))
STAND = mix(GUARDED, dict(loc=(0, -.07, 0), hips=(-2, -26, 0), chest=(-9, 8, 0), head=(6, 17, 0), thighL=(25, 8, -9), shinL=(-31, 0, 0), footL=(8, 0, 5), thighR=(-15, -10, 11), shinR=(-27, 0, 0), footR=(30, 0, -6)))  # side on, hands up, weight on the toes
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
GUARD = mix(STAND, dict(loc=(0, -.12, 0), chest=(-18, 14, 0), head=(14, 10, 0), armL=(68, -14, -4), foreL=(122, 0, 0), armR=(66, 10, 4), foreR=(124, 0, 0)))
DIZZY = dict(loc=(.02, -.12, .03), hips=(-6, 0, 5), chest=(-24, 10, 10), head=(-22, 6, 14), armL=(22, 0, -16), foreL=(30, 0, 0), armR=(6, 0, 18), foreR=(42, 0, 0), thighL=(26, 0, -10), shinL=(-44, 0, 0), thighR=(6, 0, 12), shinR=(-38, 0, 0))
SPREAD = dict(loc=(0, .06, 0), hips=(14, 0, 0), chest=(16, 0, 0), head=(14, 0, 0), armL=(30, 0, -84), foreL=(14, 0, 0), armR=(30, 0, 84), foreR=(14, 0, 0), thighL=(-30, 0, -12), shinL=(-34, 0, 0), thighR=(-8, 0, 12), shinR=(-50, 0, 0), footL=(-30, 0, 0), footR=(-30, 0, 0))
CLIPS = {  # name: (seconds, does it loop, keys)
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
    "stun": (.9, True, [(0, DIZZY), (.45, flip(DIZZY)), (.9, DIZZY)]),
    "hit": (.32, False, [(0, dict(chest=(24, 22, 0), head=(26, 10, 0), armL=(10, 0, -34), armR=(-8, 0, 34), loc=(0, -.03, .06))), (.32, dict())]),
    "rewind": (.6, True, [(0, SPREAD), (.3, mix(SPREAD, dict(loc=(0, .1, 0), chest=(22, 0, 0), armL=(20, 0, -96), armR=(20, 0, 96)))), (.6, SPREAD)]),
}
