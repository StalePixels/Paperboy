"""The colours of the game: one palette for Layer 2 and the sprites, one for the
title. Each ramp has its indexes in a row, from dark to light. A colour is three
digits from 0 to 7: red, green, blue."""

RAMPS = {
    # houses. Each of the 4 sets has roof, front, side: 4 steps each
    'roof': (0, '211 422 533 644'), 'front': (4, '432 553 664 775'), 'side': (8, '544 665 776 777'),
    'roof_b': (12, '112 224 335 446'), 'front_b': (16, '422 533 644 755'), 'side_b': (20, '444 666 677 777'),
    'roof_c': (24, '121 232 343 454'), 'front_c': (28, '334 446 557 667'), 'side_c': (32, '445 556 667 777'),
    'roof_d': (36, '321 432 543 654'), 'front_d': (40, '243 354 465 576'), 'side_d': (44, '543 654 765 776'),
    # the street
    'black': (48, '000'), 'road': (49, '111 222 333'), 'line': (52, '776'), 'walk': (53, '332 555 666 776'),
    'grass': (57, '030 140 151 262'), 'dim': (61, '112 223 334 445'), 'glass': (65, '013 125 247 577'),
    'brick': (69, '301 411 522 554'), 'metal': (73, '222 334 556 677'), 'wood': (77, '321 432 654 765'),
    'white': (81, '446 667 777'), 'stone': (84, '333 444 555 666'), 'earth': (88, '321 432 543 654'),
    'red': (92, '300 510 720 743'), 'yellow': (96, '420 640 760 774'), 'leaf': (100, '020 131 242 363'),
    'water': (104, '014 026 147 367'), 'orange': (108, '510 730 751'),
    # letters: one step for each row
    'label': (112, '772 772 763 762 752 751 740 730 772 772 763 762 752 751 740 730'),
    'digit': (128, '377 367 357 347 337 327 317 217'), 'life': (136, '777 776 765 754 743 732 721 610'),
    'paper': (144, '777 777 776 776 766 665 665 554 777 776 776 766 665 665 554 443'),
    'ticker': (160, '767 757 747 737 727 717 607 507 767 757 747 737 727 717 607 507'),
    'text': (176, '777 777 776 776 766 665 655 554'),
    # the panel and the full screens
    'frame': (184, '200 410 610 720 766'), 'slot': (189, '020 030 131'), 'night': (228, '001 002 013'),
    'skin': (232, '530 641 752'),
}
# Sprites: groups of 16. The low digit 3 is transparent, so no colour is there.
GROUPS = {
    'people': (0xC0, {'black': '000', 'white': '777', 'grey': '444', 'skin': '753', 'skin0': '531', 'red': '710',
                      'red0': '400', 'blue': '027', 'blue0': '014', 'hair': '420', 'yellow': '760', 'silver': '556',
                      'tyre': '112', 'light': '666', 'green': '151'}),
    'things': (0xD0, {'black': '000', 'white': '777', 'grey': '333', 'silver': '556', 'red': '710', 'red0': '400',
                      'orange': '740', 'yellow': '760', 'yellow0': '530', 'glass': '247', 'glass0': '125', 'brown': '431',
                      'brown0': '210', 'tyre': '112', 'light': '666'}),
    'marks': (0xF0, {'black': '000', 'white': '777', 'red': '700', 'red0': '400', 'orange': '740', 'yellow': '760',
                     'yellow0': '640', 'blue': '027', 'blue0': '013', 'cyan': '377', 'green': '160', 'pink': '735',
                     'grey': '444', 'cream': '775', 'navy': '002'}),
}
CLEAR = 227


def rgb(text):
    return tuple(int(c) * 255 // 7 for c in text)


class Palette:
    def __init__(self):
        self.colours = [(0, 0, 0)] * 256
        self.used = set()
        self.colours[CLEAR] = (255, 0, 255)

    def put(self, i, text):
        if i in self.used or i == CLEAR:
            raise ValueError('index %d twice' % i)
        self.used.add(i)
        self.colours[i] = rgb(text)

    def flat(self):
        return [v for c in self.colours for v in c]


STREET = Palette()
R = {}                          # name: list of indexes
for name, (first, text) in RAMPS.items():
    R[name] = [first + i for i in range(len(text.split()))]
    for i, t in enumerate(text.split()):
        STREET.put(first + i, t)
R['orange3'] = R['orange'] + R['orange'][2:]
R['white3'] = R['white'] + R['white'][2:]
S = {}                          # group: {colour name: index}
for name, (first, colours) in GROUPS.items():
    free = [first + i for i in range(16) if i != 3]
    S[name] = dict(zip(colours, free))
    for c, i in S[name].items():
        STREET.put(i, colours[c])
