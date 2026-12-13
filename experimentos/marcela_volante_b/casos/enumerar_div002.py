#!/usr/bin/env python3
"""Enumera distribuições exatas uniforme/interpolado/detalhado para DIV-002."""

from __future__ import annotations

import math


BLOCKS = 256
LIMIT_BITS = 16_384
CASES = {
    255: {"header": 16, "uniform_bits": 9, "interp_bits": 43,
          "detailed_bits": 65, "uniform_sse": 364_144,
          "interp_sse": 104_048, "m01_sse": 1_820_720},
    180: {"header": 24, "uniform_bits": 9, "interp_bits": 43,
          "detailed_bits": 65, "uniform_sse": 181_440,
          "interp_sse": 51_840, "m01_sse": 907_200},
}


def enumerate_case(maxval: int, case: dict[str, int]) -> tuple[int, int, int, int, int]:
    best: tuple[int, int, int, int, int] | None = None
    for detailed in range(BLOCKS + 1):
        for interpolated in range(BLOCKS - detailed + 1):
            uniform = BLOCKS - detailed - interpolated
            bits = (case["header"] + uniform * case["uniform_bits"]
                    + interpolated * case["interp_bits"]
                    + detailed * case["detailed_bits"])
            if bits > LIMIT_BITS:
                continue
            sse = uniform * case["uniform_sse"] + interpolated * case["interp_sse"]
            candidate = (sse, bits, uniform, interpolated, detailed)
            if best is None or candidate < best:
                best = candidate
    if best is None:
        raise RuntimeError(f"nenhuma distribuição viável para maxval={maxval}")
    return best


def main() -> None:
    for maxval, case in CASES.items():
        sse, bits, uniform, interpolated, detailed = enumerate_case(maxval, case)
        padding = (-bits) % 8
        physical_bytes = (bits + padding) // 8
        baseline_sse = case["m01_sse"]
        reduction = (baseline_sse - sse) / baseline_sse * 100.0
        psnr_gain = 10.0 * math.log10(baseline_sse / sse)
        print(
            f"maxval={maxval} modes=({uniform},{interpolated},{detailed}) "
            f"SSE={sse} bits={bits} padding={padding} bytes={physical_bytes} "
            f"SSE_reduction_pct={reduction:.8f} PSNR_gain_dB={psnr_gain:.8f}"
        )


if __name__ == "__main__":
    main()
