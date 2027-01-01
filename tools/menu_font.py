"""Rebuild the redistributable OFL font subset. Development only."""
import argparse
from pathlib import Path
from fontTools import subset
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parent.parent


def labels():
    text = ''.join(path.read_text(encoding='utf-8') for path in sorted((ROOT / 'src').glob('*.[hc]')))
    # Basic Latin, punctuation, kana and common Chinese player names. Also cover
    # uncommon glyphs used by the item catalog and weapon scrolls.
    text += '镶嵌曙光铠祸刃鬼人突进连斩空舞回旋化兽滑步铁虫丝纵螺胧翔砥强化连段风绕'
    chars = {ord(c) for c in text if ord(c) >= 32}
    for hi in range(0xb0, 0xf8):
        for lo in range(0xa1, 0xff):
            chars.update(map(ord, bytes([hi, lo]).decode('gb2312', 'ignore')))
    for start, end in ((32, 127), (160, 0x250), (0x400, 0x500), (0x2000, 0x2070),
                       (0x2190, 0x2200), (0x3000, 0x3100), (0xff01, 0xff60)):
        chars.update(range(start, end))
    return chars


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('collection', type=Path, help='NotoSansCJK-Medium.ttc, 2.004')
    path = parser.parse_args().collection
    with TTFont(path, fontNumber=2, recalcTimestamp=False) as font:
        if (font['name'].getDebugName(6) != 'NotoSansCJKsc-Medium' or
                not font['name'].getDebugName(5).startswith('Version 2.004;')):
            parser.error('Expected the SC face of Noto Sans CJK Medium 2.004')
        options = subset.Options()
        options.layout_features = []
        options.name_IDs = [0, 1, 2, 3, 4, 5, 6, 13, 14]
        options.hinting = False
        cut = subset.Subsetter(options)
        cut.populate(unicodes=labels())
        cut.subset(font)
        target = ROOT / 'assets' / 'panels.otf'
        font.save(target)
        print(f'{len(font.getBestCmap())} codepoints, {target.stat().st_size} bytes')
