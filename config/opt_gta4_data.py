#!/usr/bin/env python3
"""Apply Switch-optimized RAGE data settings to a user's own GTA IV .dat files.

Preserves exact CRLF (\r\n) line endings required by GTA IV parsers.
Usage:
    python config/opt_gta4_data.py --game-dir "D:/Grand Theft Auto IV" --out-dir "./out_data"
"""
from __future__ import annotations

import argparse
import pathlib
import re

VISUAL_OVERRIDES = {
    "rain.NumberParticles": "4096",
    "car.lod.distance.high": "16.00",
    "car.lod.distance.low": "55.00",
    "ped.lod.distance.high": "11.00",
    "pedincar.lod.distance.high": "7.00",
    "imposter.color.blendRange": "36.00",
    "imposter.shadow.blendRange": "12.00",
    "imposter.shadow.size1": "256.00",
    "imposter.shadow.size2": "128.00",
    "heightReflect.width": "100.00",
    "heightReflect.height": "220.00",
    "misc.Multiplier.farClipMultiplier": "1.10",
    "cam.followvehicle.blur.speed.w": "0.00",
    "cam.followvehicle.blur.cap": "0.00",
    "misc.DOFBlurMultiplier.HD": "0.00",
    "misc.DOFBlurMultiplier.SD": "0.00",
    "misc.BloomIntensityClamp.HD": "1.50",
    "misc.BloomIntensityClamp.SD": "1.50",
    "misc.CrossPMultiplier.MidBlur": "0.00",
    "misc.CrossPMultiplier.Farblur": "0.00",
    "misc.HiDof.nearBlur": "0.00",
    "misc.HiDof.midBlur": "0.00",
    "misc.HiDof.farBlur": "0.00",
}


def patch_visual_settings(src: pathlib.Path, dst: pathlib.Path) -> int:
    lines = src.read_bytes().decode("latin1").splitlines(keepends=True)
    matched = set()
    out = []
    for line in lines:
        stripped = line.lstrip()
        if stripped and not stripped.startswith("#"):
            m = re.match(r"^(\s*)(\S+)(\s+)(\S+)(.*)$", line.rstrip("\r\n"))
            if m and m.group(2) in VISUAL_OVERRIDES:
                k = m.group(2)
                nl = "\r\n" if line.endswith("\r\n") else "\n"
                line = f"{m.group(1)}{k}{m.group(3)}{VISUAL_OVERRIDES[k]}{m.group(5)}{nl}"
                matched.add(k)
        out.append(line)
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes("".join(out).encode("latin1"))
    return len(matched)


def patch_timecyc(src: pathlib.Path, dst: pathlib.Path, max_far_clip: float = 750.0) -> int:
    lines = src.read_bytes().decode("latin1").splitlines(keepends=True)
    changed = 0
    out = []
    for line in lines:
        s = line.strip()
        if s and not s.startswith("//"):
            toks = s.split()
            if len(toks) >= 25:
                try:
                    if float(toks[23]) > max_far_clip:
                        matches = list(re.finditer(r"\S+", line))
                        st, en = matches[23].span()
                        line = line[:st] + f"{max_far_clip:.2f}" + line[en:]
                        changed += 1
                except ValueError:
                    pass
        out.append(line)
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes("".join(out).encode("latin1"))
    return changed


def patch_popcycle(src: pathlib.Path, dst: pathlib.Path, ped_scale: float = 0.65, car_scale: float = 0.70) -> int:
    lines = src.read_bytes().decode("latin1").splitlines(keepends=True)
    changed = 0
    out = []
    for line in lines:
        s = line.strip()
        if s and not s.startswith("//"):
            toks = s.split()
            if len(toks) >= 10:
                try:
                    vals = [int(toks[i]) for i in range(10)]
                    new_vals = [
                        max(4, int(round(vals[0] * ped_scale))) if vals[0] > 0 else 0,
                        max(4, int(round(vals[1] * ped_scale))) if vals[1] > 0 else 0,
                        max(4, int(round(vals[2] * car_scale))) if vals[2] > 0 else 0,
                        max(4, int(round(vals[3] * car_scale))) if vals[3] > 0 else 0,
                    ]
                    matches = list(re.finditer(r"\S+", line))
                    for i in (3, 2, 1, 0):
                        st, en = matches[i].span()
                        line = line[:st] + str(new_vals[i]).rjust(en - st) + line[en:]
                    changed += 1
                except ValueError:
                    pass
        out.append(line)
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes("".join(out).encode("latin1"))
    return changed


def main() -> int:
    ap = argparse.ArgumentParser(description="Optimize GTA IV RAGE .dat files for Nintendo Switch")
    ap.add_argument("--game-dir", type=pathlib.Path, required=True, help="Path to your PC GTA IV folder")
    ap.add_argument("--out-dir", type=pathlib.Path, required=True, help="Output directory preserving relative paths")
    args = ap.parse_args()

    vs = patch_visual_settings(
        args.game_dir / "common" / "data" / "visualSettings.dat",
        args.out_dir / "common" / "data" / "visualSettings.dat",
    )
    tc = patch_timecyc(
        args.game_dir / "pc" / "data" / "timecyc.dat",
        args.out_dir / "pc" / "data" / "timecyc.dat",
    )
    pc = patch_popcycle(
        args.game_dir / "common" / "data" / "popcycle.dat",
        args.out_dir / "common" / "data" / "popcycle.dat",
    )
    print(f"Done: visualSettings={vs}/{len(VISUAL_OVERRIDES)} keys, timecyc={tc} rows clamped, popcycle={pc} rows scaled")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
