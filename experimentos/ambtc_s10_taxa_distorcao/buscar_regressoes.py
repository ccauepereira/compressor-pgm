#!/usr/bin/env python3
"""Busca reproduzível por regressões do seletor em frontiers reais V6."""
import csv
from fractions import Fraction
import itertools
import sys
from pathlib import Path

SCALE = 4096
LAMBDA_MAX = SCALE * (64 * 255 * 255 + 1)


def read(path):
    blocks = {}
    with open(path, newline="") as f:
        for row in csv.reader(f):
            if not row:
                continue
            i, option, bits, sse, code = map(int, row)
            blocks.setdefault(i, []).append((bits, sse, code))
    return blocks


def select(frontiers, budget):
    def choose(lam):
        picks = []
        for opts in frontiers:
            # Equal objective keeps the earlier option, like C's >= continue.
            picks.append(min(opts, key=lambda o: SCALE * o[1] + lam * o[0]))
        return sum(x[0] for x in picks), sum(x[1] for x in picks), picks

    bits, sse, picks = choose(0)
    if bits > budget:
        low, high = 0, LAMBDA_MAX
        while high - low > 1:
            mid = low + (high - low) // 2
            used, _, _ = choose(mid)
            if used > budget:
                low = mid
            else:
                high = mid
        bits, sse, picks = choose(high)
    if bits > budget:
        return None
    # Mirror preencher(): each block offers its best next ratio promotion.
    while bits < budget:
        best = None
        for i, opts in enumerate(frontiers):
            current = picks[i]
            nexts = [o for o in opts if o[0] > current[0] and o[1] < current[1]
                     and o[0] - current[0] <= budget - bits]
            if not nexts:
                continue
            target = min(nexts, key=lambda o: Fraction(-(current[1] - o[1]),
                                                        o[0] - current[0]))
            item = (Fraction(-(current[1] - target[1]),
                             target[0] - current[0]), i, target)
            if best is None or item < best:
                best = item
        if best is None:
            break
        _, i, target = best
        bits += target[0] - picks[i][0]
        sse += target[1] - picks[i][1]
        picks[i] = target
    return bits, sse, picks


def oracle(frontiers, budget):
    states = {0: 0}
    for opts in frontiers:
        nxt = {}
        for used, err in states.items():
            for b, e, _ in opts:
                if used + b <= budget:
                    nxt[used + b] = min(nxt.get(used + b, 1 << 62), err + e)
        states = nxt
    return min(states.values()) if states else None


def main(root):
    out = []
    for image in ("4.2.03", "5.1.10", "5.2.10", "house", "ruler"):
        b0 = read(root / "base" / f"{image}.csv")
        b1 = read(root / "exp" / f"{image}.csv")
        ids = sorted(set(b0) & set(b1))
        # Find block-local expansions while retaining the entire old frontier.
        added = {}
        for i in ids:
            old = {(x[0], x[1]) for x in b0[i]}
            extra = [x for x in b1[i] if (x[0], x[1]) not in old]
            if extra:
                added[i] = extra
        found = 0
        # Adjacent macroblocks provide real two-block constraints; sweep a
        # fixed range above the cheapest joint choice, with all candidates.
        for i in sorted(added):
            j = i + 1 if i + 1 in b0 else (i - 1 if i else None)
            if j is None or j not in b0:
                continue
            ref = [b0[i], b0[j]]
            expanded_a = [b1[i], b0[j]]
            expanded_b = [b0[i], b1[j]] if j in added else None
            for expanded in (expanded_a, expanded_b):
                if expanded is None:
                    continue
                floor = sum(min(o[0] for o in f) for f in ref)
                for budget in range(floor, floor + 97):
                    s0 = select(ref, budget)
                    s1 = select(expanded, budget)
                    if s0 is None or s1 is None:
                        continue
                    opt0, opt1 = oracle(ref, budget), oracle(expanded, budget)
                    if s1[1] > s0[1] and s1[1] > opt1:
                        out.append((image, i, j, budget, s0[1], s1[1], opt0,
                                    opt1, s0[0], s1[0]))
                        found += 1
                        break
                if found >= 1:
                    break
        print(f"{image};blocos_com_expansao={len(added)};regressoes_heuristica={found}")
    if out:
        print("image;block_a;block_b;budget;ref_sse;expanded_sse;oracle_ref;oracle_exp;ref_bits;expanded_bits")
        for row in out:
            print(";".join(map(str, row)))


if __name__ == "__main__":
    main(Path(sys.argv[1]))
