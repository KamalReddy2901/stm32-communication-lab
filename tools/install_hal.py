"""Usage: python tools/install_hal.py projects/A_UART [generated_project_path]
Run AFTER generating CubeMX project files. Copies application only, retains vendor Drivers/startup/linker."""
from pathlib import Path
import shutil,sys
if len(sys.argv) not in (2,3):raise SystemExit(__doc__)
src=Path(sys.argv[1]);dst=Path(sys.argv[2]) if len(sys.argv)==3 else src
if not (dst/'Drivers/STM32F4xx_HAL_Driver').is_dir() or not (dst/'Core/Src').is_dir():raise SystemExit('Generate the CubeF4 project first; Drivers and Core/Src must exist.')
for f in (src/'HAL_Source/Core').rglob('*'):
    if f.is_file():
        t=dst/'Core'/f.relative_to(src/'HAL_Source/Core');t.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(f,t);print('Installed',t)
