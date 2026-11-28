"""drive.py SESSION: plays tinytetris in a 100x30 tmux pane for the catalog
preview (asciiverse/record.sh).

The well is read from the pane with its colours (capture-pane -e): a block
is two cells drawn in reverse video, its colour telling which of the seven
pieces it belongs to. A new piece is the one sitting in the top rows that
was not there before; matching its cells against the game's own block table
gives its turn and column. For every turn and column the driver drops the
piece in a copy of the well and scores the result (lines cleared, then a
low stack with few holes and an even top), turns the piece with 'w', reads
the well again to see where the turn left it, walks it with the arrows and
drops it with 's'. Plays until SECONDS_LIMIT (default 50) has passed."""
import os, re, subprocess, sys, time

S = sys.argv[1]
secs = float(os.environ.get("SECONDS_LIMIT", "50"))
TMUX = ["tmux", "-L", os.environ.get("TMUX_SOCKET", "default")]
W, H = 10, 20

# the game's block table: {w-1,h-1}{x0,y0}..{x3,y3}, two bits each
BLOCK = [[431424, 598356, 431424, 598356],
         [427089, 615696, 427089, 615696],
         [348480, 348480, 348480, 348480],
         [599636, 431376, 598336, 432192],
         [411985, 610832, 415808, 595540],
         [247872, 799248, 247872, 799248],
         [614928, 399424, 615744, 428369]]


def num(p, r, k):
    return 3 & BLOCK[p][r] >> k


def cells(p, r):
    # (row, col) offsets, as set_piece writes them
    return [(num(p, r, i * 2), num(p, r, i * 2 + 2)) for i in range(0, 8, 2)]


def width(p, r):
    return num(p, r, 16) + 1


def key(*k):
    subprocess.run(TMUX + ["send-keys", "-t", S, *k])


SGR = re.compile(r"\x1b\[([0-9;]*)m")


def screen():
    out = subprocess.run(TMUX + ["capture-pane", "-p", "-e", "-t", S],
                         capture_output=True, text=True).stdout
    rows = []
    for line in out.split("\n")[:30]:
        row, rev, fg, i = [], False, 0, 0
        while i < len(line):
            m = SGR.match(line, i)
            if m:
                for a in (m.group(1) or "0").split(";"):
                    a = int(a or 0)
                    if a == 0:
                        rev, fg = False, 0
                    elif a == 7:
                        rev = True
                    elif a == 27:
                        rev = False
                    elif 30 <= a <= 37:
                        fg = a - 30
                    elif a == 39:
                        fg = 0
                i = m.end()
                continue
            ch = line[i]
            i += 1
            if ch in "\x0e\x0f":
                continue
            row.append((ch, fg if rev else 0))
        rows.append(row + [(" ", 0)] * (100 - len(row)))
    return rows + [[(" ", 0)] * 100] * (30 - len(rows))


def corner(rows):
    for y, r in enumerate(rows):
        text = "".join(ch for ch, _ in r)
        for mark in ("┌", "lqqqq"):
            x = text.find(mark)
            if x >= 0:
                return y, x
    return None


def well(rows, c):
    oy, ox = c
    return [[rows[oy + 1 + y][ox + 1 + 2 * x][1] for x in range(W)]
            for y in range(H)]


def find_piece(g, old):
    """The new piece: coloured cells that were empty in the settled well.
    Returns (p, r, x, y) or None."""
    new = {(y, x) for y in range(H) for x in range(W)
           if g[y][x] and not old[y][x]}
    if not new:
        return None
    y0, x0 = min(new)
    p = g[y0][x0] - 1
    if not 0 <= p < 7:
        return None
    for r in range(4):
        for x in range(W - width(p, r) + 1):
            for y in range(H - num(p, r, 18)):
                if {(dy + y, dx + x) for dy, dx in cells(p, r)} == new:
                    return p, r, x, y
    return None


def drop(g, p, r, x, y0=0):
    """The well after dropping piece p turned r at column x, and the lines it
    cleared; None if it does not fit."""
    occ = [[1 if v else 0 for v in row] for row in g]
    cs = cells(p, r)
    if x < 0 or x + width(p, r) > W:
        return None
    y = y0
    if any(occ[dy + y][dx + x] for dy, dx in cs):
        return None
    while all(dy + y + 1 < H and not occ[dy + y + 1][dx + x] for dy, dx in cs):
        y += 1
    for dy, dx in cs:
        occ[dy + y][dx + x] = 1
    kept = [row for row in occ if not all(row)]
    lines = H - len(kept)
    return [[0] * W for _ in range(lines)] + kept, lines


def score(g, lines):
    heights = []
    holes = 0
    for x in range(W):
        h = 0
        seen = False
        for y in range(H):
            if g[y][x]:
                if not seen:
                    h = H - y
                    seen = True
            elif seen:
                holes += 1
        heights.append(h)
    bump = sum(abs(heights[i] - heights[i + 1]) for i in range(W - 1))
    return lines * 8 - sum(heights) * 0.5 - holes * 3.5 - bump * 0.35 \
        - max(heights) * 0.3


def settled(g, piece):
    p, r, x, y = piece
    s = [row[:] for row in g]
    for dy, dx in cells(p, r):
        s[dy + y][dx + x] = 0
    return s


def main():
    start = time.time()
    time.sleep(1.0)
    old = [[0] * W for _ in range(H)]
    while time.time() - start < secs:
        rows = screen()
        c = corner(rows)
        if c is None:
            time.sleep(0.1)
            continue
        g = well(rows, c)
        piece = find_piece(g, old)
        if piece is None:
            time.sleep(0.05)
            continue
        p, r, x, _ = piece
        base = settled(g, piece)
        best = None
        for tr in range(4):
            for tx in range(W - width(p, tr) + 1):
                res = drop(base, p, tr, tx, piece[3])
                if res is None:
                    continue
                v = score(*res)
                if best is None or v > best[0]:
                    best = (v, tr, tx, res[0])
        if best is None:
            break
        _, tr, tx, after = best
        turns = (tr - r) % 4
        if turns:
            key(*["w"] * turns)
            time.sleep(0.08)
            seen = find_piece(well(screen(), c), base)
            now = seen[2] if seen and seen[1] == tr else None
            x = now if now is not None else x
        moves = tx - x
        if moves:
            key(*(["Right"] * moves if moves > 0 else ["Left"] * -moves))
        time.sleep(0.25)
        key("s")
        time.sleep(0.12)
        old = after
        time.sleep(0.35)


main()
