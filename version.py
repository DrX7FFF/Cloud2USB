# Version (git describe) et carte (nom de l'environnement sans _ota…) inscrites dans le programme
import subprocess
Import("projenv")
v = subprocess.run(["git", "describe", "--tags", "--always", "--dirty"], capture_output=True, text=True).stdout.strip() or "inconnue"
projenv.Append(CPPDEFINES=[("FW_VERSION", projenv.StringifyMacro(v)), ("FW_BOARD", projenv.StringifyMacro(projenv["PIOENV"].split("_")[0]))])
