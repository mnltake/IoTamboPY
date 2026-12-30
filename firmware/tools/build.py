#!/usr/bin/env python3
"""Windows/Linux Python entry point; no MSYS or Make required."""
import argparse, json, os, shutil, subprocess, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)
def tool(name):
    exe = "arm-none-eabi-" + name
    env = os.getenv("ARM_TOOLCHAIN", "")
    default = Path(r"C:\Program Files (x86)\GNU Arm Embedded Toolchain\10 2021.10\bin")
    candidates = []
    if env:
        candidates += [Path(env)/exe, Path(env)/"bin"/exe]
    found = shutil.which(exe)
    if found:
        candidates.append(Path(found))
    candidates += [default/exe, Path(r"C:\t\bin")/exe]
    for p in candidates:
        for q in (p, Path(str(p)+".exe")):
            if q.is_file():
                return str(q.resolve())
    raise SystemExit(f"Cannot find {exe}. Add GCC bin to PATH or set ARM_TOOLCHAIN to its bin folder.")
def run(args):
    print(">", subprocess.list2cmdline([str(x) for x in args]), flush=True)
    subprocess.run([str(x) for x in args], check=True)
def build(profile):
    out = ROOT/"Build"/profile
    out.mkdir(parents=True, exist_ok=True)
    cc=tool("gcc")
    inc=["User","Libraries/PY32F0xx_HAL_Driver/Inc",
         "Libraries/CMSIS/Device/PY32F0xx/Include","Libraries/CMSIS/Core/Include"]
    arch=["-mcpu=cortex-m0plus","-mthumb"]
    common=arch+["-DPY32F002Ax5","-DUSE_HAL_DRIVER", "-Os","-g3","-ffunction-sections","-fdata-sections","-flto"]
    if profile=="bench": common+=["-DBENCH_MODE=1"]
    if profile=="commission": common+=["-DFORCE_E220_WRITE=1","-DBENCH_MODE=1"]
    flags=common+["-std=c11","-Wall","-Wextra"]+[f"-I{i}" for i in inc]
    sources=sorted(Path("User").glob("*.c"))+sorted(Path("Libraries/PY32F0xx_HAL_Driver/Src").glob("*.c"))+[Path("Libraries/CMSIS/Device/PY32F0xx/Source/system_py32f0xx.c")]
    start=Path("Libraries/CMSIS/Device/PY32F0xx/Source/gcc/startup_py32f002a.s")
    objs=[]; compdb=[]
    for src in sources+[start]:
        obj=out/src.with_suffix(".o");obj.parent.mkdir(parents=True,exist_ok=True)
        args=[cc]+(flags if src.suffix==".c" else arch+["-g3"])+["-c",str(src),"-o",str(obj)]
        run(args);objs.append(str(obj))
        if src.suffix==".c": compdb.append({"directory":str(ROOT),"file":str(ROOT/src),"arguments":args})
    elf=out/"app.elf"; ld="Libraries/LDScripts/py32f002ax5.ld"
    run([cc]+arch+["-flto","-Os","-specs=nano.specs","-specs=nosys.specs","-T",ld,
        "-Wl,--gc-sections","-Wl,--print-memory-usage","-Wl,-Map="+str(out/"app.map")]+objs+["-o",str(elf)])
    for fmt in ["binary","ihex"]:
        run([tool("objcopy"),"-O",fmt,str(elf),str(out/("app.bin" if fmt=="binary" else "app.hex"))])
    run([tool("size"),str(elf)])
    (out/"compile_commands.json").write_text(json.dumps(compdb,indent=2),encoding="utf-8")
    print("Build complete:",elf)
    return elf
def main():
    p=argparse.ArgumentParser()
    p.add_argument("action",choices=["build","flash","clean","probe"])
    p.add_argument("--profile",choices=["release","bench","commission"],default="release")
    a=p.parse_args()
    if a.action=="clean":
        shutil.rmtree(ROOT/"Build",ignore_errors=True);return
    if a.action=="probe":
        run([sys.executable,"-m","pyocd","list"]);return
    elf=build(a.profile)
    if a.action=="flash":
        # Sector erase, not chip erase. Linker reserves final 4KiB for ID.
        run([sys.executable,"-m","pyocd","load","-t","py32f002ax5","--erase","sector",str(elf)])
if __name__=="__main__":
    try: main()
    except subprocess.CalledProcessError as e: sys.exit(e.returncode)
