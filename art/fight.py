# The fighting animations. Every blow winds up, snaps out fast, hangs for a moment, then recovers.
import math
from moves import mix, flip, stand, STAND, GUARD, CLIPS, FALL_A, TUCK

def ease(a, b, t):  # part of the way (or past) from one pose to another
    z = (0, 0, 0)
    return {k: tuple(x + (y - x) * t for x, y in zip(a.get(k, z), b.get(k, z))) for k in set(a) | set(b)}
# How far through the strike each part of the body is at the halfway point. The hips and legs lead, the chest follows,
# the upper arm comes next and the forearm unfolds last, so the fist travels in a curve and snaps out at the end.
LEAD = {"loc": .7, "hips": .78, "thighL": .75, "thighR": .75, "shinL": .7, "shinR": .7, "footL": .7, "footR": .7, "chest": .62, "head": .45, "armL": .5, "armR": .5, "foreL": .18, "foreR": .18}
def arc(a, b):
    z = (0, 0, 0)
    return {k: tuple(x + (y - x) * LEAD.get(k, .5) for x, y in zip(a.get(k, z), b.get(k, z))) for k in set(a) | set(b)}
def blow(secs, wind, out, after=None, t=(.13, .27, .42, .66), end=STAND):
    """t: when it is wound up, when it lands, how long it hangs, and the follow-through."""
    after = after or ease(out, end, .6)
    return (secs, False, [(0, ease(STAND, wind, .4)), (t[0] * .55 * secs, ease(STAND, wind, .88)), (t[0] * secs, wind), ((t[0] + (t[1] - t[0]) * .55) * secs, arc(wind, out)), (t[1] * secs, out),
        (t[2] * secs, ease(wind, out, 1.07)), (t[3] * secs, after), ((t[3] + (1 - t[3]) * .55) * secs, ease(after, end, 1.08)), (secs, end)])  # ...and it settles just past rest before it stops
LUNGE = dict(thighL=(44, 10, -8), shinL=(-44, 0, 0), footL=(2, 0, 4), thighR=(-34, -8, 10), shinR=(-18, 0, 0), footR=(6, 0, 0))
PIVOT = dict(thighL=(30, 6, -8), shinL=(-36, 0, 0), thighR=(-26, 16, 8), shinR=(-30, 0, 0), footR=(-14, 0, 0))
SQUAT = dict(thighL=(62, 6, -14), shinL=(-74, 0, 0), footL=(14, 0, 4), thighR=(34, -8, 16), shinR=(-84, 0, 0), footR=(44, 0, 0))

# --- pistons: boxing. The shoulders turn right through each punch, so the arm aims back the other way.
def S(*ps, **k): return mix(STAND, *ps, k)
jab0 = blow(.34, S(loc=(0, -.09, .03), hips=(-2, -18, 0), chest=(-8, 18, 0), armL=(30, -8, -16), foreL=(124, 0, 0)),
    S(LUNGE, loc=(0, -.13, -.14), hips=(-6, -34, 0), chest=(-12, -20, -3), head=(12, 48, 0), armL=(96, 52, 0), foreL=(3, 0, 0), armR=(40, 8, 12), foreR=(128, 0, 0)))
cross0 = blow(.36, S(loc=(0, -.10, .03), hips=(-2, -44, 0), chest=(-6, -14, 4), head=(6, 54, 0), armR=(4, -10, 26), foreR=(128, 0, 0), armL=(56, 24, -6), foreL=(84, 0, 0)),
    S(PIVOT, loc=(0, -.13, -.18), hips=(-8, 24, 0), chest=(-14, 34, 4), head=(14, -50, 0), armR=(96, -56, 0), foreR=(3, 0, 0), armL=(44, -10, -8), foreL=(130, 0, 0)))
hook0 = blow(.46, S(PIVOT, loc=(0, -.13, 0), hips=(-4, 12, 4), chest=(-12, 30, 10), head=(8, -36, 0), armL=(18, 26, -46), foreL=(84, 0, 0), armR=(44, 6, 8), foreR=(128, 0, 0)),
    S(loc=(0, -.11, -.10), hips=(-2, -48, -3), chest=(-8, -32, -8), head=(8, 70, 0), armL=(8, 6, -88), foreL=(84, 0, 0), armR=(46, 6, 8), foreR=(128, 0, 0), thighL=(26, -20, -8), footL=(-16, 0, 0)),
    S(loc=(0, -.1, -.06), hips=(0, -60, 0), chest=(-8, -44, -8), head=(8, 84, 0), armL=(24, -30, -62), foreL=(98, 0, 0), armR=(44, 6, 8), foreR=(124, 0, 0)))
WIND0 = S(loc=(0, -.18, .07), hips=(-4, -52, 0), chest=(-8, -34, -6), head=(8, 78, 0), armR=(-52, -10, 30), foreR=(112, 0, 0), armL=(84, 66, -4), foreL=(30, 0, 0), thighL=(34, 14, -8), shinL=(-40, 0, 0), thighR=(-18, -12, 14), shinR=(-52, 0, 0), footR=(40, 0, 0))
smash0 = blow(.5, WIND0, S(LUNGE, loc=(0, -.22, -.34), hips=(-16, 34, 0), chest=(-20, 32, 4), head=(26, -60, 0), armR=(106, -62, 0), foreR=(0, 0, 0), armL=(-52, 10, -26), foreL=(44, 0, 0), thighL=(64, 4, -6), shinL=(-62, 0, 0), thighR=(-52, 12, 8), shinR=(-6, 0, 0), footR=(-22, 0, 0)), t=(.07, .24, .5, .74))
# --- sonics: open, sweeping arms
sweep = S(PIVOT, loc=(0, -.11, -.10), hips=(-4, 22, 0), chest=(-10, 34, 2), head=(10, -46, 0), armR=(82, 4, 4), foreR=(16, 0, 0), armL=(-18, 0, -30), foreL=(70, 0, 0))
jabR1 = blow(.34, S(loc=(0, -.09, .03), hips=(0, -46, 0), chest=(-2, -30, 0), head=(4, 68, 0), armR=(70, -62, 22), foreR=(26, 0, 0)), sweep)
jabL1 = blow(.34, S(loc=(0, -.09, .03), hips=(0, 4, 0), chest=(-2, 34, 0), head=(4, -32, 0), armL=(70, 62, -22), foreL=(26, 0, 0)),
    S(LUNGE, loc=(0, -.11, -.10), hips=(-4, -44, 0), chest=(-10, -30, -2), head=(10, 66, 0), armL=(82, 2, -4), foreL=(16, 0, 0), armR=(-18, 0, 30), foreR=(70, 0, 0)))
def turn_(y, **k): return S(hips=(-2, y, 0), **k)
out1 = dict(armR=(4, 0, 90), foreR=(4, 0, 0), armL=(50, 0, -10), foreL=(120, 0, 0))
hook1 = (.5, False, [(0, turn_(-50, chest=(-6, -10, 0))), (.07, turn_(-120, chest=(-10, -20, 0), head=(6, 60, 0), armR=(40, 30, 20), loc=(0, -.13, 0))), (.12, turn_(-200, chest=(-8, -14, 0), head=(6, 70, 0), **mix(out1, dict(armR=(30, 10, 60), loc=(0, -.12, -.04))))),
    (.165, turn_(-272, chest=(-6, -14, 0), head=(6, -70, 0), **mix(out1, dict(loc=(0, -.10, -.1))))), (.23, turn_(-304, chest=(-6, -26, 0), head=(6, -40, 0), **mix(out1, dict(loc=(0, -.10, -.08))))), (.36, turn_(-360, chest=(-8, -6, 0))), (.5, turn_(-386))])
WIND1 = S(loc=(0, -.14, .05), hips=(6, -8, 0), chest=(16, 6, 0), head=(-8, 2, 0), armL=(58, 62, -34), foreL=(22, 0, 0), armR=(58, -62, 34), foreR=(22, 0, 0))
smash1 = blow(.5, WIND1, S(LUNGE, loc=(0, -.16, -.2), hips=(-14, 0, 0), chest=(-22, 2, 0), head=(26, 0, 0), armL=(92, -14, 2), foreL=(6, 0, 0), armR=(92, 14, -2), foreR=(6, 0, 0)), t=(.07, .22, .5, .74))
# --- anvils: clubbing, everything behind it
jabR2 = blow(.42, S(loc=(0, -.06, .05), hips=(6, -44, 0), chest=(10, -24, -8), head=(0, 60, 0), armR=(158, -10, 26), foreR=(74, 0, 0), armL=(70, 40, -8), foreL=(60, 0, 0)),
    S(PIVOT, loc=(0, -.2, -.16), hips=(-14, 24, 0), chest=(-38, 34, 8), head=(34, -48, 0), armR=(74, -34, 0), foreR=(12, 0, 0), armL=(-24, 0, -26), foreL=(70, 0, 0)))
jabL2 = blow(.42, S(loc=(0, -.06, .05), hips=(6, 10, 0), chest=(10, 30, 8), head=(0, -34, 0), armL=(158, 10, -26), foreL=(74, 0, 0)),
    S(LUNGE, loc=(0, -.2, -.16), hips=(-14, -40, 0), chest=(-38, -26, -8), head=(34, 58, 0), armL=(74, 30, 0), foreL=(12, 0, 0), armR=(-24, 0, 26), foreR=(70, 0, 0)))
hook2 = blow(.52, S(loc=(0, -.2, .06), hips=(-6, -60, 0), chest=(-16, -40, -14), head=(14, 88, 0), armR=(-26, -30, 58), foreR=(30, 0, 0), armL=(60, 60, 0), foreL=(40, 0, 0), thighR=(10, -14, 16), shinR=(-72, 0, 0)),
    S(PIVOT, loc=(0, -.05, -.16), hips=(4, 34, 0), chest=(8, 42, 8), head=(-4, -66, 0), armR=(96, -20, 10), foreR=(52, 0, 0), armL=(-30, 0, -30), foreL=(60, 0, 0)),
    S(loc=(0, -.03, -.1), hips=(6, 50, 0), chest=(14, 48, 8), head=(-4, -84, 0), armR=(130, 34, 0), foreR=(64, 0, 0), armL=(-30, 0, -30), foreL=(60, 0, 0)))
WIND2 = S(loc=(0, -.02, .06), hips=(12, -10, 0), chest=(26, 4, 0), head=(-18, 6, 0), armL=(168, 6, -4), foreL=(62, 0, 0), armR=(168, -6, 4), foreR=(62, 0, 0))
smash2 = blow(.5, WIND2, S(SQUAT, loc=(0, -.38, -.12), hips=(-26, -4, 0), chest=(-52, 2, 0), head=(56, 0, 0), armL=(74, 6, 0), foreL=(4, 0, 0), armR=(74, -6, 0), foreR=(4, 0, 0)), t=(.07, .24, .52, .78))
# --- talons: slashes
slash = S(PIVOT, loc=(0, -.17, -.12), hips=(-8, 24, 0), chest=(-26, 40, 14), head=(22, -54, 0), armR=(54, 34, 0), foreR=(18, 0, 0), armL=(-34, 0, -34), foreL=(60, 0, 0))
jabR3 = blow(.3, S(loc=(0, -.07, .03), hips=(2, -44, 0), chest=(4, -28, -10), head=(0, 64, 0), armR=(128, -54, 30), foreR=(48, 0, 0)), slash)
jabL3 = blow(.3, S(loc=(0, -.07, .03), hips=(2, 8, 0), chest=(4, 30, 10), head=(0, -32, 0), armL=(128, 54, -30), foreL=(48, 0, 0)),
    S(LUNGE, loc=(0, -.17, -.12), hips=(-8, -44, 0), chest=(-26, -34, -14), head=(22, 68, 0), armL=(54, -30, 0), foreL=(18, 0, 0), armR=(-34, 0, 34), foreR=(60, 0, 0)))
hook3 = blow(.42, S(loc=(0, -.05, .05), hips=(8, -10, 0), chest=(18, 6, 0), head=(-10, 2, 0), armL=(120, 58, -40), foreL=(50, 0, 0), armR=(120, -58, 40), foreR=(50, 0, 0)),
    S(LUNGE, loc=(0, -.18, -.2), hips=(-14, 0, 0), chest=(-32, 2, 0), head=(34, 0, 0), armL=(66, -44, 0), foreL=(10, 0, 0), armR=(58, 44, 0), foreR=(10, 0, 0)))
WIND3 = S(loc=(0, -.2, .05), hips=(-8, -30, 0), chest=(-14, -6, 0), head=(12, 36, 0), armL=(-20, 10, -36), foreL=(80, 0, 0), armR=(-30, -10, 36), foreR=(90, 0, 0))
smash3 = blow(.5, WIND3, S(LUNGE, loc=(0, -.16, -.3), hips=(-18, 0, 0), chest=(-22, 2, 0), head=(32, 0, 0), armL=(104, 4, 0), foreL=(8, 0, 0), armR=(104, -4, 0), foreR=(8, 0, 0)), S(loc=(0, -.1, .05), hips=(8, 30, 0), chest=(8, 40, 0), head=(0, -50, 0), armL=(30, -10, 0), foreL=(110, 0, 0), armR=(40, 20, 0), foreR=(100, 0, 0)), t=(.07, .24, .42, .66))

# --- attacks that come out of moving
KICKING = dict(loc=(0, .0, -.08), hips=(-4, 84, 34), chest=(-6, -22, -18), head=(4, -60, -10), thighR=(8, 0, 62), shinR=(-2, 0, 0), footR=(-40, 0, 0), thighL=(-4, -30, -4), shinL=(-14, 0, 0), armL=(50, -16, -8), foreL=(116, 0, 0), armR=(-24, 0, 44), foreR=(24, 0, 0))
kick = (.46, False, [(0, S(hips=(-2, 6, 6), thighR=(62, 0, 18), shinR=(-96, 0, 0))), (.055, S(hips=(-4, 56, 22), chest=(-8, -8, -8), head=(4, -40, 0), thighR=(34, 0, 52), shinR=(-112, 0, 0), thighL=(-4, -20, -4))), (.12, KICKING), (.18, ease(STAND, KICKING, 1.05)), (.28, S(hips=(-2, 40, 12), thighR=(40, 0, 30), shinR=(-84, 0, 0))), (.46, STAND)])
rush_wind = dict(loc=(0, -.02, 0), hips=(-18, -44, 0), chest=(-4, -34, 0), head=(16, 70, 0), armR=(-60, -10, 34), foreR=(112, 0, 0), armL=(86, 60, 0), foreL=(30, 0, 0), thighR=(76, 0, 8), shinR=(-96, 0, 0), thighL=(-18, 0, -6), shinL=(-22, 0, 0))
rush_out = dict(loc=(0, .04, -.1), hips=(-44, 22, 0), chest=(-10, 34, 4), head=(50, -44, 0), armR=(132, -50, 0), foreR=(0, 0, 0), armL=(-58, 0, -28), foreL=(70, 0, 0), thighR=(-30, 0, 8), shinR=(-34, 0, 0), footR=(-44, 0, 0), thighL=(36, 0, -8), shinL=(-96, 0, 0), footL=(-20, 0, 0))
rush = (.44, False, [(0, ease(STAND, rush_wind, .7)), (.05, rush_wind), (.125, rush_out), (.22, ease(rush_wind, rush_out, 1.06)), (.32, mix(FALL_A, dict(hips=(-12, 0, 0)))), (.44, STAND)])
dive_pose = dict(loc=(0, .02, 0), hips=(34, -34, 6), chest=(-34, 10, 0), head=(6, 26, 0), thighR=(26, 8, 4), shinR=(-2, 0, 0), footR=(34, 0, 0), thighL=(108, 0, -12), shinL=(-132, 0, 0), footL=(-20, 0, 0), armL=(58, 14, -18), foreL=(110, 0, 0), armR=(-44, 0, 46), foreR=(30, 0, 0))
dive = (.6, False, [(0, mix(dive_pose, dict(thighR=(98, 8, 4), shinR=(-120, 0, 0), hips=(6, -20, 0)))), (.09, dive_pose), (.35, mix(dive_pose, dict(armR=(-50, 0, 52), thighR=(24, 8, 4)))), (.6, dive_pose)])
rise_low = S(SQUAT, loc=(0, -.4, 0), hips=(-12, -54, 0), chest=(-26, -34, -12), head=(20, 84, 0), armR=(-28, -8, 22), foreR=(104, 0, 0), armL=(58, 40, 0), foreL=(96, 0, 0))
rise_up = dict(loc=(0, .1, -.04), hips=(8, 30, 0), chest=(22, 44, 0), head=(16, -50, 0), armR=(176, -10, -4), foreR=(8, 0, 0), armL=(-6, 0, -16), foreL=(96, 0, 0), thighL=(96, 0, -6), shinL=(-112, 0, 0), thighR=(-16, 0, 4), shinR=(-6, 0, 0), footR=(-40, 0, 0))
riser = (.46, False, [(0, ease(STAND, rise_low, .8)), (.04, rise_low), (.105, rise_up), (.2, mix(rise_up, dict(hips=(8, 110, 0), head=(16, -20, 0)))), (.3, mix(rise_up, dict(hips=(4, 200, 0), head=(10, 0, 0), thighL=(60, 0, -6)))), (.46, mix(FALL_A, dict(hips=(0, 340, 0))))])
def air(y, **k): return mix(KICKING, dict(loc=(0, .06, 0), hips=(-4, y, 30), thighL=(56, 0, -10), shinL=(-96, 0, 0)), k)
ricochet = (.5, False, [(0, mix(TUCK, dict(loc=(0, -.08, 0), chest=(-30, 0, 0), hips=(0, -150, 0), head=(0, 0, 0)))), (.06, air(-70, thighR=(40, 0, 40), shinR=(-110, 0, 0))), (.13, air(84)), (.2, air(130)), (.3, air(220, thighR=(40, 0, 26), shinR=(-80, 0, 0), hips=(-2, 220, 10))), (.4, mix(FALL_A, dict(hips=(0, 300, 0)))), (.5, mix(FALL_A, dict(hips=(0, 350, 0))))])
phase_a = S(SQUAT, loc=(0, -.36, -.1), hips=(-20, 16, 0), chest=(-30, 40, 6), head=(36, -44, 0), armR=(62, 74, 0), foreR=(74, 0, 0), armL=(-40, 0, -30), foreL=(40, 0, 0))
phase_b = S(LUNGE, loc=(0, -.42, -.24), hips=(-22, -48, 0), chest=(-30, -48, -8), head=(40, 84, 0), armR=(70, -62, 40), foreR=(4, 0, 0), armL=(-50, 0, -36), foreL=(30, 0, 0), thighL=(86, 8, -8), shinL=(-80, 0, 0), thighR=(-40, -8, 12), shinR=(-40, 0, 0))
phase = (.36, False, [(0, phase_a), (.03, phase_a), (.09, phase_b), (.18, ease(phase_a, phase_b, 1.08)), (.36, STAND)])
WINNER = dict(loc=(0, -.01, 0), hips=(0, -14, 1), chest=(5, 4, 0), head=(6, 10, -4), armL=(8, 0, -20), foreL=(34, 0, 0), armR=(44, 22, 6), foreR=(112, 0, 0), thighL=(4, 0, -9), shinL=(-6, 0, 0), thighR=(-4, -14, 9), shinR=(-5, 0, 0))

for g, js in enumerate(((jab0, cross0, hook0, smash0), (jabL1, jabR1, hook1, smash1), (jabL2, jabR2, hook2, smash2), (jabL3, jabR3, hook3, smash3))):
    for n, c in zip(("jabL", "jabR", "hook", "smash"), js): CLIPS[f"{n}{g}"] = c
for g, w in enumerate((WIND0, WIND1, WIND2, WIND3)): CLIPS[f"charge{g}"] = (.5, True, [(0, w), (.25, mix(w, dict(chest=tuple(v * 1.07 for v in w["chest"])))), (.5, w)])
bounce = S(loc=(0, -.02, -.01), chest=(-7, 9, 0), armL=(43, 6, -11), armR=(30, -4, 13), thighL=(19, 8, -9), shinL=(-20, 0, 0), thighR=(-11, -10, 11), shinR=(-18, 0, 0), footR=(22, 0, -6))
def idle_keys():  # four bounces, the weight drifting from foot to foot and the guard breathing with it
    keys = []
    for i in range(9):
        k = i % 8; drift = math.sin(k / 8 * math.tau); up = i % 2 == 0
        p = mix(STAND if up else bounce, dict(hips=(-2, -26 + 5 * drift, 2 * drift), head=(6 - 2 * drift, 17 - 6 * drift, 0), loc=(.025 * drift, -.07 if up else -.095, 0)))
        p["armL"] = (40 + 6 * drift, 6, -12); p["armR"] = (26 - 5 * drift, -4, 14)
        keys.append((i * .21, p))
    return keys
CLIPS.update({"idle": (1.68, True, idle_keys()), "kick": kick, "rush": rush, "dive": dive, "riser": riser, "ricochet": ricochet, "phase": phase,
    "block": (1.2, True, [(0, GUARD), (.6, mix(GUARD, dict(loc=(0, -.135, 0)))), (1.2, GUARD)]),
    "winner": (3, True, [(0, WINNER), (1.5, mix(WINNER, dict(chest=(8, 2, 0), head=(9, 6, -6), loc=(.01, -.015, 0)))), (3, WINNER)])})

# ------------------------------------------------------------------ your own hands
# Each fist, seen from your eyes: right, up, towards you (metres), how far the fist is rolled over, how far the elbow sticks out, wrist.
# cam turns your head: up, left, tilt (degrees).
def hand(x, y, z, roll=40, pole=35, wrist=0): return (x, y, z, roll, pole, wrist)
def fp(L, R, cam=(0, 0, 0)): return tuple(L) + tuple(R) + tuple(cam)
def swap(p): return fp((-p[6],) + tuple(p[7:12]), (-p[0],) + tuple(p[1:6]), (p[12], -p[13], -p[14]))
nL, nR = hand(-.17, -.205, -.37), hand(.185, -.225, -.335)
N = fp(nL, nR)
def part(a, b, t): return tuple(x + (y - x) * t for x, y in zip(a, b))
def bend(wind, out):  # halfway through a blow: the fist has moved across and up, but stays close until the arm snaps straight
    w = [.55, .62, .28, .7, .7, .5]
    return tuple(a + (b - a) * (w[i % 6] if i < 12 else .4) for i, (a, b) in enumerate(zip(wind, out)))
def swing(wind, out, follow=None, t=(.12, .26, .42, .66)):  # the fist arrives just before the hit lands (a third of the way in), never after
    follow = follow or part(out, N, .55)
    return (1, False, [(0, part(N, wind, .5)), (t[0], wind), ((t[0] + t[1]) / 2, bend(wind, out)), (t[1], out), (t[2], part(wind, out, 1.05)), (t[3], follow), (t[3] + (1 - t[3]) * .55, part(follow, N, 1.06)), (1, N)])
def both(x, y, z, roll=40, pole=35, cam=(0, 0, 0)): return fp(hand(-x, y, z, roll, pole), hand(x, y, z, roll, pole), cam)
FP = {
    "idle": (1.7, True, [(0, N), (.8, fp(hand(-.168, -.193, -.375), hand(.183, -.234, -.33)))]),
    "run": (1, True, [(0, fp(hand(-.16, -.17, -.43, 30), hand(.23, -.30, -.22, 30))), (.25, fp(hand(-.2, -.255, -.34, 30), hand(.2, -.255, -.34, 30))), (.5, fp(hand(-.23, -.30, -.22, 30), hand(.16, -.17, -.43, 30))), (.75, fp(hand(-.2, -.255, -.34, 30), hand(.2, -.255, -.34, 30)))]),
    "slide": (1.2, True, [(0, fp(hand(-.33, -.25, -.22, 70, 70), hand(.2, -.17, -.37))), (.6, fp(hand(-.34, -.235, -.23, 70, 70), hand(.2, -.18, -.365)))]),
    "air": (1.4, True, [(0, both(.27, -.19, -.33, 60, 60)), (.7, both(.28, -.17, -.32, 60, 65))]),
    "wall": (.5, True, [(0, fp(hand(-.36, -.02, -.33, 100, 80, 30), hand(.2, -.26, -.28))), (.25, fp(hand(-.36, .0, -.35, 100, 80, 30), hand(.2, -.25, -.3)))]),
    "climb": (.44, True, [(0, fp(hand(-.15, .08, -.34, 80), hand(.15, -.2, -.3, 80))), (.22, fp(hand(-.15, -.2, -.3, 80), hand(.15, .08, -.34, 80)))]),
    "vault": (.36, False, [(0, fp(hand(-.18, -.22, -.42), nR)), (.14, fp(hand(-.2, -.34, -.40, 90, 60), hand(.32, -.2, -.28, 60, 60), (0, 0, 2))), (.36, N)]),
    "mantle": (.42, False, [(0, both(.16, .1, -.36, 85)), (.2, both(.18, -.22, -.34, 85, 60)), (.42, both(.2, -.36, -.26, 85, 70))]),
    "zip": (1, True, [(0, fp(hand(-.06, .25, -.28, 0, 60), hand(.24, -.24, -.3))), (.5, fp(hand(-.06, .26, -.27, 0, 60), hand(.25, -.22, -.31)))]),
    "dash": (.4, False, [(0, both(.3, -.24, -.24, 70, 60)), (.1, both(.38, -.27, -.12, 80, 70)), (.4, both(.26, -.2, -.32, 60, 60))]),
    "block": (1.4, True, [(0, both(.085, -.115, -.27, 5, 12)), (.7, both(.083, -.122, -.265, 5, 12))]),
    "stun": (.8, True, [(0, fp(hand(-.26, -.31, -.28), hand(.22, -.36, -.26), (0, 0, 3))), (.4, fp(hand(-.22, -.36, -.26), hand(.26, -.31, -.28), (0, 0, -3)))]),
    "rewind": (.6, True, [(0, both(.3, -.06, -.36, 80, 70)), (.3, both(.32, -.03, -.35, 80, 70))]),
    "kick": (.42, False, [(0, N), (.1, fp(hand(-.2, -.12, -.28), hand(.3, -.25, -.2, 60, 60), (3, -2, -2))), (.22, fp(hand(-.19, -.13, -.29), hand(.3, -.25, -.2, 60, 60), (2, -1, -1))), (.42, N)]),
    "charge0": (.4, True, [(0, fp(hand(-.1, -.16, -.43, 60), hand(.3, -.11, -.09, 60, 70))), (.2, fp(hand(-.1, -.163, -.43, 60), hand(.302, -.107, -.085, 60, 70)))]),
    "charge1": (.4, True, [(0, both(.42, -.06, -.27, 10, 80)), (.2, both(.424, -.056, -.265, 10, 80))]),
    "charge2": (.4, True, [(0, both(.12, .2, -.26, 10, 60)), (.2, both(.12, .206, -.255, 10, 60))]),
    "charge3": (.4, True, [(0, both(.3, -.24, -.14, 70, 60)), (.2, both(.303, -.236, -.135, 70, 60))]),
    "jabL0": swing(fp(hand(-.21, -.19, -.26), nR), fp(hand(-.02, -.075, -.68, 95, 60), hand(.17, -.2, -.27), (.4, -.9, .4))),
    "jabR0": swing(fp(hand(-.15, -.18, -.4), hand(.24, -.19, -.2)), fp(hand(-.14, -.17, -.25), hand(.02, -.07, -.72, 95, 60), (.4, 1.4, -.8))),
    "hook0": (1, False, [(0, fp(hand(-.27, -.18, -.3, 40, 60), hand(.17, -.18, -.27))), (.13, fp(hand(-.42, -.15, -.26, 50, 85), hand(.16, -.17, -.25), (0, 1.5, -.8))), (.24, fp(hand(-.3, -.085, -.48, 70, 95), hand(.16, -.17, -.25))), (.33, fp(hand(.06, -.06, -.54, 80, 100), hand(.17, -.18, -.24), (.3, -2.4, 1.6))), (.46, fp(hand(.22, -.09, -.43, 80, 100), hand(.18, -.19, -.25), (.2, -2.8, 1.8))), (.7, fp(hand(.0, -.2, -.36, 50, 60), nR)), (1, N)]),
    "smash0": swing(fp(hand(-.1, -.16, -.43, 60), hand(.32, -.11, -.06, 60, 70), (0, -1.5, .5)), fp(hand(-.34, -.27, -.14, 60, 70), hand(.01, -.055, -.78, 100, 60), (1, 2.6, -1.6)), t=(.05, .22, .5, .76)),
    "jabL1": swing(fp(hand(-.46, -.1, -.3, 0, 60), nR), fp(hand(.1, -.08, -.53, 20, 70), hand(.22, -.24, -.26), (0, -1.6, .8)), fp(hand(.25, -.14, -.38, 20, 70), nR)),
    "jabR1": swing(fp(nL, hand(.46, -.1, -.3, 0, 60)), fp(hand(-.22, -.24, -.26), hand(-.1, -.08, -.53, 20, 70), (0, 1.6, -.8)), fp(nL, hand(-.25, -.14, -.38, 20, 70))),
    "hook1": swing(fp(hand(-.2, -.2, -.27), hand(-.25, -.11, -.3, 70, 100), (0, 2.4, -1)), fp(hand(-.18, -.2, -.28), hand(.26, -.07, -.56, 70, 80), (0, -3, 2)), fp(nL, hand(.5, -.12, -.3, 60, 70))),
    "smash1": swing(both(.5, -.03, -.25, 10, 80), both(.07, -.06, -.56, 15, 70, (1.4, 0, 0)), t=(.05, .2, .5, .74)),
    "jabL2": swing(fp(hand(-.23, .2, -.2, 30, 60), nR, (1.2, 0, 0)), fp(hand(-.03, -.13, -.58, 40, 50), nR, (-1.8, -.8, .6)), fp(hand(.04, -.34, -.46, 40, 50), nR, (-1, 0, 0))),
    "jabR2": swing(fp(nL, hand(.23, .2, -.2, 30, 60), (1.2, 0, 0)), fp(nL, hand(.03, -.13, -.58, 40, 50), (-1.8, .8, -.6)), fp(nL, hand(-.04, -.34, -.46, 40, 50), (-1, 0, 0))),
    "hook2": swing(fp(hand(-.14, -.18, -.4), hand(.5, -.36, -.14, 30, 70), (-1, -2, 1)), fp(hand(-.3, -.26, -.18), hand(.02, -.06, -.58, 60, 80), (1, 3, -2)), fp(hand(-.28, -.26, -.2), hand(-.24, .06, -.42, 60, 90), (1.4, 3, -2))),
    "smash2": swing(both(.1, .36, -.22, 10, 60, (2.5, 0, 0)), both(.085, -.16, -.62, 20, 50, (-3.5, 0, 0)), both(.09, -.38, -.5, 20, 50, (-2, 0, 0)), t=(.05, .22, .42, .7)),
    "jabL3": swing(fp(hand(-.38, .19, -.28, 70, 70), nR, (.6, 1, -.6)), fp(hand(.02, -.05, -.56, 70, 80), nR, (-.5, -1.2, 1)), fp(hand(.3, -.32, -.38, 70, 80), nR)),
    "jabR3": swing(fp(nL, hand(.38, .19, -.28, 70, 70), (.6, -1, .6)), fp(nL, hand(-.02, -.05, -.56, 70, 80), (-.5, 1.2, -1)), fp(nL, hand(-.3, -.32, -.38, 70, 80))),
    "hook3": swing(both(.46, .16, -.26, 70, 80, (1.4, 0, 0)), both(.02, -.06, -.58, 70, 80, (-1.6, 0, 0)), fp(hand(.26, -.26, -.42, 70, 80), hand(-.26, -.26, -.42, 70, 80))),
    "smash3": swing(both(.32, -.25, -.1, 70, 60), both(.15, -.06, -.68, 80, 60, (.6, 0, 0)), both(.12, -.22, -.26, 60, 50, (-1, 0, 0)), t=(.05, .22, .4, .62)),
    "rush": swing(fp(hand(-.08, -.15, -.46, 60), hand(.34, -.12, -.08, 60, 70), (1, -2, 1)), fp(hand(-.36, -.28, -.12, 60, 70), hand(.0, -.05, -.8, 100, 60), (-1.2, 2.4, -1.6)), t=(.1, .28, .55, .78)),
    "dive": (1, False, [(0, N), (.15, fp(hand(-.26, -.13, -.28, 30), hand(.4, -.16, -.16, 70, 70), (0, 0, -2))), (1, fp(hand(-.27, -.12, -.27, 30), hand(.41, -.15, -.15, 70, 70), (0, 0, -2)))]),
    "riser": swing(fp(hand(-.18, -.16, -.3), hand(.16, -.44, -.22, 10, 30), (-3, 0, 0)), fp(hand(-.24, -.3, -.22), hand(.05, .12, -.56, -20, 30), (4, 1, -1)), fp(hand(-.24, -.3, -.22), hand(.08, .34, -.36, -20, 40), (2, 0, 0)), t=(.07, .24, .5, .74)),
    "ricochet": swing(fp(hand(-.14, -.1, -.3), hand(.2, -.16, -.3), (0, -2, 5)), fp(hand(-.18, -.12, -.28), hand(.44, -.2, -.18, 70, 70), (0, 2, -6)), t=(.08, .27, .5, .76)),
    "phase": swing(fp(hand(-.3, -.26, -.18), hand(-.28, -.14, -.3, 70, 100), (0, 1.5, 1.5)), fp(hand(-.36, -.28, -.14), hand(.36, -.09, -.54, 80, 80), (-.5, -2.5, -2)), fp(nL, hand(.52, -.2, -.24, 70, 70)), t=(.05, .22, .48, .74)),
}
for k, (secs, loop, keys) in list(FP.items()):
    if loop: FP[k] = (secs, loop, keys + [(secs, keys[0][1])])
