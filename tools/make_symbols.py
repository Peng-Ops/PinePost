"""Regenerate the six original 12 px math symbols. Only needed to change outlines.
Use Python 3.10 and fontTools 4.63. Ordinary builds use art/symbols.ttf.
"""
from pathlib import Path
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

# Pixel rows start at ascender level 10. No base font file is read or modified.
less = [
    ".......",
    ".....##",
    "...##..",
    ".##....",
    "#......",
    ".##....",
    "...##..",
    ".....##",
    ".......",
    "#######",
]
floor = ["#...."] * 9 + ["#####"]
patterns = {
    ".notdef": ["#####"] + ["#...#"] * 8 + ["#####"],
    "minus": ["......."] * 5 + ["#######"],
    "infinity": ["..........."] * 2 + [
        ".###...###.",
        "#...#.#...#",
        "#....#....#",
        "#....#....#",
        "#...#.#...#",
        ".###...###.",
    ],
    "lessequal": less,
    "greaterequal": [row[::-1] for row in less],
    "floorleft": floor,
    "floorright": [row[::-1] for row in floor],
}
fb = FontBuilder(1200, isTTF=True)
fb.setupGlyphOrder(list(patterns))
fb.setupCharacterMap(dict(zip(map(ord, "−∞≤≥⌊⌋"), list(patterns)[1:])))
glyphs = {}
metrics = {}
for name, rows in patterns.items():
    pen = TTGlyphPen(None)
    for y, row in enumerate(rows):
        for x, pixel in enumerate(row):
            if pixel != "#":
                continue
            a, b = x * 100 + 50, (9 - y) * 100
            pen.moveTo((a, b))
            pen.lineTo((a, b + 100))
            pen.lineTo((a + 100, b + 100))
            pen.lineTo((a + 100, b))
            pen.closePath()
    glyphs[name] = pen.glyph()
    metrics[name] = (100 * (len(rows[0]) + 1), 50)
fb.setupGlyf(glyphs)
fb.setupHorizontalMetrics(metrics)
fb.setupHorizontalHeader(ascent=1300, descent=-300, lineGap=0)
fb.setupNameTable({
    "familyName": "Pine Post Symbols",
    "styleName": "Regular",
    "psName": "PinePostSymbols-Regular",
    "uniqueFontIdentifier": "Pine Post Symbols Regular 1.0",
    "fullName": "Pine Post Symbols Regular",
    "version": "Version 1.0",
})
fb.setupOS2(sTypoAscender=1300, sTypoDescender=-300, sTypoLineGap=0,
            usWinAscent=1300, usWinDescent=300, fsType=0)
fb.setupPost()
fb.font.recalcTimestamp = False
fb.font["head"].created = fb.font["head"].modified = 3820000000
fb.save(Path(__file__).resolve().parents[1] / "art" / "symbols.ttf")
