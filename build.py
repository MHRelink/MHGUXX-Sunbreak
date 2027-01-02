"""Stage both Relink targets using the project SDK and toolchains."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess

HERE = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('stage', type=Path)
    parser.add_argument('--sdk', type=Path, default=os.environ.get('MHGU_RELINK_SDK'))
    parser.add_argument('--test-unlock', action='store_true', help='Enable a temporary unlock in the village menu')
    parser.add_argument('--planner',type=Path,help='Local graduation.py output')
    args = parser.parse_args()
    if args.planner and args.test_unlock:
        parser.error("Planner has no inventory limits")
    if not args.sdk or not (args.sdk/'runtime/mod_native.h').is_file():
        parser.error('Set MHGU_RELINK_SDK to a Relink Native SDK root (17 or 18)')
    if args.stage.exists():
        parser.error('Choose a new empty stage path')
    out = args.stage/'runtime_mods/sunbreak-core'
    out.mkdir(parents=True)
    common = ['-std=c11', '-O2', '-shared', '-Wall', '-Wextra', '-Werror',
              f'-DSB_TEST_UNLOCK={int(args.test_unlock)}', '-I', str(args.sdk/'runtime'), '-I', str(HERE/'include'), str(HERE/'src/core.c')]
    if args.planner:
        common[:0]=['-DSB_PLANNER','-I',str(args.planner)]
    subprocess.run([os.environ['MHGU_WINDOWS_CC'], *common, '-static-libgcc', '-o', out/'sunbreak.dll'],check=True)
    subprocess.run([os.environ['MHGU_ANDROID_CLANG'], '--target=aarch64-linux-android29', *common,
                    '-fPIC', '-fvisibility=hidden', '-Wl,-z,max-page-size=16384', '-Wl,--no-undefined', '-ldl', '-lm',
                    '-o', out/'libsunbreak.so'],check=True)
    shutil.copyfile(HERE/'mod.ini',out/'mod.ini')
    shutil.copytree(HERE/"assets", out/"assets")
    if args.planner:
        for sheet in ('common','cmn_equipicon','message_window','lobby_common','cmn_icon','common_mr','cmn_icon_mr'):
            shutil.copyfile(args.planner/(sheet+'.png'),out/'assets'/(sheet+'.png'))
        manifest=out/'mod.ini'
        manifest.write_text(manifest.read_text().replace('0.4.0','2.9.0'))
        guide='曙光毕业配装-使用说明.txt'
        (args.stage/guide).write_text((HERE/guide).read_text('utf-8'), encoding='utf-8-sig')
        return
    guide = '曙光系统核心-使用说明.txt'
    (args.stage/guide).write_text((HERE/guide).read_text('utf-8'), encoding='utf-8-sig')


if __name__ == '__main__':
    main()
