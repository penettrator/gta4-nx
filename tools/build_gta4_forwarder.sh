#!/usr/bin/env bash
# Offline 4-core Switch HOME forwarder build for GTA IV (custom icon + author penettrator).
set -euo pipefail

repo=/pc2nx
out=/output
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"

git -c safe.directory=/loader -C /loader archive 9853bd9167d5a7f0c5fdf935864245c1fbcf8282 |
  tar -x --one-top-level=loader
git -c safe.directory=/packer -C /packer archive 745b16ecfc9ce055743067d200572204cb2aac6c |
  tar -x --one-top-level=packer

export TITLE_ID=0150433247340000
export NRO_PATH=sdmc:/switch/pc2nx_gta4/pc2nx_gta4.nro
mkdir control exefs romfs

cp "$repo/build/games/gta4/forwarder/icon_256.jpg" control/icon_AmericanEnglish.dat
cp "$repo/build/games/gta4/forwarder/icon_256.jpg" control/icon_Russian.dat

python3 - "$repo/build/switch-a64/games/gta4/pc2nx_gta4_dk.nro" <<'PY'
import json
import os
import struct
import sys
from pathlib import Path

icon = Path("control/icon_AmericanEnglish.dat").read_bytes()
assert icon[:2] == b"\xff\xd8" and len(icon) <= 131072, f"Bad icon JPEG ({len(icon)} B)"

nro = Path(sys.argv[1]).read_bytes()
assert nro[0x10:0x14] == b"NRO0"
assets, = struct.unpack_from("<I", nro, 0x18)
assert nro[assets:assets + 4] == b"ASET"
offset, size = struct.unpack_from("<QQ", nro, assets + 24)
assert size == 0x4000 and assets + offset + size <= len(nro)
nacp = bytearray(nro[assets + offset:assets + offset + size])

title = b"Grand Theft Auto IV"
author = b"penettrator"
for i in range(16):
    base = i * 0x300
    nacp[base:base + 0x200] = title.ljust(0x200, b"\x00")
    nacp[base + 0x200:base + 0x300] = author.ljust(0x100, b"\x00")

nacp[0x3025] = 0  # StartupUserAccount: None
struct.pack_into("<I", nacp, 0x302C, 0x00000201)  # AmericanEnglish (bit 0) + Russian (bit 9)
nacp[0x3034] = 0  # Screenshot: Allow
nacp[0x3035] = 0  # VideoCapture: Disable
nacp[0x3080:0x3090] = bytes(16)  # Account and device save-data sizes
Path("control/control.nacp").write_bytes(nacp)

descriptor = Path("loader/hbl.json")
config = json.loads(descriptor.read_text())
config.update(
    name="Grand Theft Auto IV", address_space_type=3, system_resource_size="0x0", version="0x0",
    optimize_memory_allocation=False, disable_device_address_space_merge=False,
    enable_alias_region_extra_size=False, prevent_code_reads=False, signature_key_generation=0,
)
for field in ("title_id", "program_id"):
    for suffix in ("", "_range_min", "_range_max"):
        config[field + suffix] = "0x" + os.environ["TITLE_ID"]
core_caps, = [cap for cap in config["kernel_capabilities"] if cap["type"] == "kernel_flags"]
core_caps["value"].update(lowest_cpu_id=0, highest_cpu_id=3)
for cap in config["kernel_capabilities"]:
    if cap["type"] == "debug_flags":
        cap["value"] = dict(allow_debug=False, force_debug=True, force_debug_prod=False)
descriptor.write_text(json.dumps(config))

source = Path("loader/source/main.c")
source.write_text(source.read_text().replace("void NORETURN ", "void __attribute__((noreturn)) "))
for name in ("nextNroPath", "nextArgv"):
    Path("romfs", name).write_text(os.environ["NRO_PATH"])
PY

make -C loader -j4 RELEASE=1 ROMFS= >loader.log 2>&1 || { tail -30 loader.log; exit 1; }
elf2nso loader/hbl.elf exefs/main
npdmtool loader/hbl.json exefs/main.npdm

python3 - <<'PY'
import json
import os
import struct
from pathlib import Path

npdm = Path("exefs/main.npdm").read_bytes()
assert npdm[:4] == b"META" and ((npdm[0xC] >> 1) & 7) == 3
checks = dict(title_id=os.environ["TITLE_ID"], address_space_bits=39)
for name, meta_offset, caps_offset in (("ACI0", 0x70, 0x30), ("ACID", 0x78, 0x230)):
    start, = struct.unpack_from("<I", npdm, meta_offset)
    offset, size = struct.unpack_from("<II", npdm, start + caps_offset)
    flags, = [flag for flag, in struct.iter_unpack("<I", npdm[start+offset:start+offset+size])
              if flag & 15 == 7]
    assert ((flags >> 16) & 255, (flags >> 24) & 255) == (0, 3)
    priorities = sorted(((flags >> 4) & 63, (flags >> 10) & 63))
    assert priorities[0] <= 0x2B and priorities[1] >= 0x3B
    checks[name] = dict(cpu_ids=[0, 1, 2, 3], thread_priority_range=priorities)
nacp = Path("control/control.nacp").read_bytes()
assert nacp[0x3034:0x3036] == b"\0\0"
title = nacp[0:0x200].split(b"\x00", 1)[0].decode("utf-8")
author = nacp[0x200:0x300].split(b"\x00", 1)[0].decode("utf-8")
assert author == "penettrator"
icon_size = Path("control/icon_AmericanEnglish.dat").stat().st_size
path = os.environ["NRO_PATH"]
assert all(Path("romfs", name).read_text() == path for name in ("nextNroPath", "nextArgv"))
checks.update(
    title=title,
    author=author,
    icon_size=icon_size,
    screenshots=True,
    video_capture=False,
    nro_path=path,
)
Path("forwarder-validation.json").write_text(json.dumps(checks, indent=2) + "\n")
PY

cp packer/config.mk.template packer/config.mk
make -C packer -j4 >packer.log 2>&1 || { tail -30 packer.log; exit 1; }
mkdir packaged
umask 077
awk -F '=' '$1 ~ /^[[:space:]]*(header_key|key_area_key_application_00)[[:space:]]*$/' \
  /run/keys/prod.keys >packing.keys
if ! packer/hacbrewpack --titleid "$TITLE_ID" -k packing.keys --nologo \
    --keygeneration 1 --nspdir packaged >pack.log 2>&1; then
  echo "hacBrewPack failed." >&2
  exit 1
fi

python3 - "packaged/$TITLE_ID.nsp" <<'PY'
import struct
import sys
from pathlib import Path

package = Path(sys.argv[1]).read_bytes()
magic, count, string_size = struct.unpack_from("<4sII", package)
assert magic == b"PFS0" and count == 3
table_end = 16 + 24 * count
data_start = table_end + string_size
for offset, size, name_offset, _ in struct.iter_unpack("<QQII", package[16:table_end]):
    name = package[table_end + name_offset:data_start].split(b"\0", 1)[0]
    assert name_offset < string_size and name.endswith(b".nca")
    assert size > 0 and data_start + offset + size <= len(package)
PY
install -m 644 "packaged/$TITLE_ID.nsp" "$out/GTAIV-Switch-forwarder.nsp"
install -m 644 forwarder-validation.json "$out/forwarder-validation.json"
install -m 644 loader/LICENSE.md "$out/LICENSE-Forwarder-Mod.txt"
sha256sum "$out/GTAIV-Switch-forwarder.nsp"
