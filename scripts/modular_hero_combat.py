"""Prototype combat poses for the modular A-pose rig (degrees, bone-local)."""

ATTACKS = ("basic_1", "basic_2", "basic_3", "q", "e", "f", "r")


def pose(right, left, chest=(0, 0, 0), legs=None):
    upper_r, elbow_r = right
    upper_l, elbow_l = left
    return {
        "upperarm_r": upper_r,
        "forearm_r": (elbow_r, 0, 0),
        "upperarm_l": upper_l,
        "forearm_l": (elbow_l, 0, 0),
        "chest": chest,
        **(legs or {}),
    }


def arm(pitch, yaw, roll, elbow):
    return ((pitch, yaw, roll), elbow)


FIGHTER_GUARD = pose(arm(-50, 0, -12, -90), arm(-48, 0, 14, -88), (8, 0, 0))
ASSASSIN_GUARD = pose(arm(-33, 0, -28, -62), arm(-32, 0, 30, -68), (15, 0, 0))
MAGE_GUARD = pose(arm(-37, 0, -24, -68), arm(-52, 0, 25, -62))
ARCHER_GUARD = pose(arm(-25, 0, -28, -75), arm(-53, 0, 28, -45), (0, -18, 0))

# Impact poses in attack order. Windups pull away from the impact pose.
FIGHTER = (
    pose(arm(-95, 5, -10, -15), arm(-53, 0, 16, -94), (12, 25, 0)),
    pose(arm(-50, 0, -16, -94), arm(-98, 5, 12, -13), (12, -25, 0)),
    pose(arm(-78, 0, -10, -12), arm(-75, 0, 13, -15), (23, 0, 0)),
    pose(arm(-133, 0, -12, -22), arm(-50, 0, 18, -88), (-10, 20, 0)),
    pose(arm(-25, 0, -45, -30), arm(-28, 0, 45, -30), (12, -55, 0),
         {"thigh_r": (-65, 0, -34), "shin_r": (14, 0, 0)}),
    pose(arm(-98, 0, -8, -28), arm(-51, 0, 20, -92), (31, 20, 0)),
    pose(arm(-47, 0, -15, -12), arm(-47, 0, 15, -12), (38, 0, 0),
         {"thigh_r": (-36, 0, 0), "thigh_l": (-36, 0, 0),
          "shin_r": (48, 0, 0), "shin_l": (48, 0, 0)}),
)
ASSASSIN = (
    pose(arm(-84, 20, 28, -17), arm(-41, 0, 30, -76), (21, 32, 0)),
    pose(arm(-44, 0, -30, -72), arm(-84, -20, -28, -17), (21, -32, 0)),
    pose(arm(-90, 15, 25, -20), arm(-90, -15, -25, -20), (25, 0, 0)),
    pose(arm(-84, 22, 32, -12), arm(-83, -22, -30, -14), (17, 0, 0)),
    pose(arm(-105, 0, -10, -8), arm(-44, 0, 32, -72), (25, 14, 0)),
    pose(arm(-52, 0, -34, -70), arm(-52, -20, -25, -18), (36, -38, 0),
         {"thigh_l": (-36, 0, 0), "shin_l": (50, 0, 0)}),
    pose(arm(-77, 25, 37, -11), arm(-77, -25, -37, -11), (29, 0, 0)),
)
MAGE = (
    pose(arm(-73, 0, -18, -28), arm(-65, 0, 20, -45), (10, 12, 0)),
    pose(arm(-82, 12, -14, -24), arm(-64, 0, 38, -38), (8, -15, 0)),
    pose(arm(-68, 0, -20, -54), arm(-88, 0, 8, -25), (14, 0, 0)),
    pose(arm(-82, 0, -16, -14), arm(-68, 0, 24, -32), (17, 12, 0)),
    pose(arm(-69, 10, -14, -35), arm(-92, 0, 16, -13), (12, 0, 0)),
    pose(arm(-85, 0, -12, -39), arm(-85, 0, 12, -39), (6, 0, 0)),
    pose(arm(-134, 0, -19, -25), arm(-115, 0, 36, -23), (-11, 0, 0)),
)
ARCHER = tuple(
    pose(arm(pitch, -12, -28, -112), arm(pitch-28, 5, 16, -10), (0, twist, 0))
    for pitch, twist in ((-49, -27), (-55, -30), (-62, -25), (-58, -35),
                         (-50, -22), (-54, -30), (-78, -24))
)
CLASS_POSES = {
    "fighter": (FIGHTER_GUARD, FIGHTER),
    "assassin": (ASSASSIN_GUARD, ASSASSIN),
    "mage": (MAGE_GUARD, MAGE),
    "archer": (ARCHER_GUARD, ARCHER),
}


def combat_frames(hero_id, base_frames):
    frames = dict(base_frames)
    guard = base_frames["guard"][0][2] if hero_id == "knight" else CLASS_POSES[hero_id][0]
    pitch, yaw, roll = guard["chest"]
    breath = dict(guard, chest=(pitch+2, yaw, roll))
    frames["guard"] = [(1, -.035, guard), (21, -.025, breath), (41, -.035, guard)]
    if hero_id == "knight":
        return frames

    _, impacts = CLASS_POSES[hero_id]
    for clip, impact in zip(ATTACKS, impacts, strict=True):
        windup = dict(guard)
        for bone in ("upperarm_r", "upperarm_l", "forearm_r", "forearm_l", "chest"):
            ready = guard[bone]
            strike = impact[bone]
            windup[bone] = tuple(a + .35*(a-b) for a, b in zip(ready, strike, strict=True))
        # 30 intervals at 30 fps, with contact at the catalog's default 0.5.
        frames[clip] = [(1, -.035, guard), (10, -.065, windup),
                        (16, -.045, impact), (26, -.015, guard), (31, -.035, guard)]

    if hero_id in ("mage", "archer"):
        recoil = dict(guard, pelvis=(-14, 0, 0), thigh_r=(-37, 0, 0),
                      thigh_l=(20, 0, 0), shin_r=(34, 0, 0))
        land = dict(guard, pelvis=(10, 0, 0), thigh_l=(-26, 0, 0), shin_l=(43, 0, 0))
        frames["dodge"] = [(1, 0, guard), (7, .065, recoil), (14, -.12, land), (21, 0, guard)]
    return frames
