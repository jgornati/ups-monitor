# Le pasa a la carga por WiFi la clave OTA_PASSWORD de include/secrets.h, para
# tenerla en un solo lugar y que no quede escrita en platformio.ini.
import re
from pathlib import Path

Import("env")

secrets = Path(env.subst("$PROJECT_INCLUDE_DIR")) / "secrets.h"
match = re.search(r'^\s*#define\s+OTA_PASSWORD\s+"([^"]+)"', secrets.read_text(), re.M)
if not match:
    raise SystemExit("Falta OTA_PASSWORD en include/secrets.h")
env.Append(UPLOADERFLAGS=[f'--auth="{match.group(1)}"'])
