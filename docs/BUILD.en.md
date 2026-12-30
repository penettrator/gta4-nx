# Building from Source — GTA4-NX

[Русский](BUILD.ru.md)

The static recompiler engine lives in the upstream repository:
👉 **https://github.com/kkozhelin/pc2nx**

## Prerequisites

- Clone of `https://github.com/kkozhelin/pc2nx`.
- Windows host: VS 2022 Build Tools + LLVM 19 (`clang-cl`, `clang`, `lld`).
- Switch cross-build: Docker `devkitpro/devkita64:latest`.
- Your own copy of `GTAIV.exe` (Complete Edition).

## 1. Emit LLVM 19 IR & Compile Shards

```powershell
x86recomp.exe "D:\Grand Theft Auto IV\GTAIV.exe" `
  --indirect config/indirect_targets.json `
  --namespace gta4_exe `
  --shard-size 2500 `
  --static-imports `
  --no-exit-flags `
  --x87-msvc-abi `
  --auto-crt-hooks `
  --profile-counts gta4_dk_va_counts.tsv `
  --icp-profile icp_profile.tsv `
  --emit-llvm build/v3/llvm_audit/gta4_a64_ll/gen_gta4

python tools/build_switch_clang.py `
  --target gta4 --input-format llvm `
  --gen-dir build/v3/llvm_audit/gta4_a64_ll `
  --out-dir build/switch-a64-clang-gta4-llvm `
  --hot-opt O2 --thinlto --sample-pgo `
  --profile gta4_dk_training.tsv --clean
```

## 2. Build `pc2nx_gta4_dk.nro` (`deko3d`)

```bash
docker run --rm -v "$PWD:/pc2nx" -w /pc2nx devkitpro/devkita64:latest \
  cmake --build /pc2nx/build/switch-a64 --target pc2nx_gta4_dk_nro -j 1
```

## 3. Build the 4-Core HOME Forwarder (`.nsp`)

Requires your own `prod.keys` (never distribute or commit keys!).

```bash
docker run --rm --network none \
  -v "$PWD:/pc2nx:ro" \
  -v "$PWD/build/tools/forwarder-mod:/loader:ro" \
  -v "$PWD/build/tools/hacbrewpack:/packer:ro" \
  -v "/path/to/prod.keys:/run/keys/prod.keys:ro" \
  -v "$PWD/out:/output" \
  devkitpro/devkita64:latest bash /pc2nx/tools/build_gta4_forwarder.sh
```
