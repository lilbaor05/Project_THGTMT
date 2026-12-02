"""SDK-header compile check only: not generated-project link or board test.
Run python -I check_firmware.py --sdk <SDK> --reference <BLE-project>.
Uses reference generated includes read-only, never builds/writes the old lab.
Both safety-gated and enabled sensor branches compile; enabled pins below are
synthetic compile-only definitions, NOT a hardware wiring recommendation.
"""
import argparse
import pathlib
import re
import subprocess
import sys
p=argparse.ArgumentParser()
p.add_argument('--sdk',required=True,type=pathlib.Path)
p.add_argument('--reference',required=True,type=pathlib.Path)
a=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1]
build=root/'build'
assert build.is_dir()
make=a.reference/'GNU ARM v12.2.1 - Default'/'subdir.mk'
line=next(x for x in make.read_text(encoding='utf-8').splitlines() if 'arm-none-eabi-gcc ' in x)
includes=[]
for old in re.findall(r'-I"([^"]+)"',line):
    if '/simplicity_sdk_5/' in old:
        rel=old.split('/simplicity_sdk_5/',1)[1].lstrip('/')
        path=a.sdk/rel
    else:
        path=pathlib.Path(old)
    if path.is_dir(): includes+=['-I',str(path)]
for rel in ['platform/driver/i2cspm/inc','platform/emdrv/gpiointerrupt/inc',
            'platform/middleware/glib/glib','platform/middleware/glib/dmd',
            'platform/middleware/glib','platform/middleware/glib/config',
            'hardware/driver/memlcd/inc']:
    includes+=['-I',str(a.sdk/rel)]
includes+=['-I',str(root/'common'),'-I',str(root/'firmware')]
base=['arm-none-eabi-gcc','-std=c11','-mcpu=cortex-m33','-mthumb',
      '-mfpu=fpv5-sp-d16','-mfloat-abi=hard','-Wall','-Wextra','-Werror',
      '-DEFR32MG21A020F1024IM32=1','-DSL_COMPONENT_CATALOG_PRESENT=1',
      '-DCMSIS_NVIC_VIRTUAL=1','-DCMSIS_NVIC_VIRTUAL_HEADER_FILE="cmsis_nvic_virtual.h"',
      '-DSL_CODE_COMPONENT_CORE=core','-DSL_CODE_COMPONENT_SLEEPTIMER=sleeptimer',
      '-imacros','sl_gcc_preinclude.h']+includes
sources=['firmware/main.c','firmware/app.c','firmware/sensors.c',
         'common/protocol.c','common/sensor_math.c']
for rel in sources:
    subprocess.run(base+['-c',str(root/rel),'-o',str(build/(pathlib.Path(rel).stem+'.o'))],check=True)
subprocess.run(base+['-DDA_WIRING_VERIFIED=1','-DDA_SHT_VARIANT=1',
    '-DDA_DHT_PORT=gpioPortC','-DDA_DHT_PIN=2',
    '-DDA_SHT_SCL_PORT=gpioPortB','-DDA_SHT_SCL_PIN=0',
    '-DDA_SHT_SDA_PORT=gpioPortB','-DDA_SHT_SDA_PIN=1',
    '-c',str(root/'firmware/sensors.c'),'-o',str(build/'sensors_enabled_compile_only.o')],check=True)
print('PASS: firmware objects compile against reference SDK headers; NOT linked/generated/flashed.')
