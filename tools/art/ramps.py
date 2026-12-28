"""The colours of Layer 2 in play: ramps of 8 steps from dark to light, 3 bits for each of
red, green and blue. Index 0 is black. Index 227 is transparent."""

RAMPS = {
    #          dark                                                   light
    'steel':  (0o001, 0o112, 0o223, 0o334, 0o445, 0o556, 0o667, 0o777),
    'iron':   (0o000, 0o001, 0o112, 0o122, 0o223, 0o233, 0o334, 0o445),
    'white':  (0o222, 0o333, 0o444, 0o555, 0o556, 0o666, 0o667, 0o777),
    'army':   (0o010, 0o020, 0o120, 0o130, 0o231, 0o241, 0o352, 0o463),
    'olive':  (0o110, 0o210, 0o220, 0o321, 0o431, 0o442, 0o553, 0o664),
    'tree':   (0o000, 0o010, 0o011, 0o021, 0o121, 0o131, 0o142, 0o253),
    'grass':  (0o010, 0o020, 0o030, 0o130, 0o140, 0o250, 0o361, 0o472),
    'brick':  (0o100, 0o200, 0o210, 0o310, 0o311, 0o421, 0o522, 0o633),
    'mortar': (0o000, 0o100, 0o100, 0o110, 0o200, 0o211, 0o221, 0o322),
    'earth':  (0o100, 0o110, 0o210, 0o211, 0o321, 0o432, 0o543, 0o654),
    'wood':   (0o100, 0o110, 0o210, 0o310, 0o320, 0o421, 0o532, 0o643),
    'ochre':  (0o110, 0o210, 0o320, 0o420, 0o530, 0o641, 0o752, 0o764),
    'stone':  (0o111, 0o112, 0o222, 0o223, 0o333, 0o334, 0o444, 0o555),
    'rust':   (0o100, 0o200, 0o300, 0o400, 0o510, 0o620, 0o730, 0o751),
    'rubber': (0o000, 0o000, 0o001, 0o111, 0o111, 0o112, 0o222, 0o333),
    'glass':  (0o001, 0o002, 0o013, 0o124, 0o235, 0o346, 0o457, 0o677),
    'shade':  (0o000, 0o001, 0o001, 0o011, 0o012, 0o112, 0o122, 0o123),
    'navy':   (0o000, 0o001, 0o002, 0o012, 0o013, 0o123, 0o234, 0o345),
    'sea':    (0o002, 0o013, 0o023, 0o024, 0o134, 0o245, 0o356, 0o577),
    'snow':   (0o234, 0o345, 0o445, 0o456, 0o556, 0o667, 0o677, 0o777),
}
NAMES = list(RAMPS)
CLEAR = 227


def index(ramp, step):
    return 1 + 8 * NAMES.index(ramp) + max(0, min(7, step))


def colours():
    """256 colours of 9 bits."""
    p = [0] * 256
    for r in NAMES:
        for s, c in enumerate(RAMPS[r]):
            p[index(r, s)] = (c >> 6 & 7) << 6 | (c >> 3 & 7) << 3 | (c & 7)
    p[CLEAR] = 7 << 6 | 0 << 3 | 7
    return p


def rgb(c):
    return tuple((c >> s & 7) * 255 // 7 for s in (6, 3, 0))
