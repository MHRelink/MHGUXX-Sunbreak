"""Compile and run the native, in-memory core tests in a temporary directory."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('work', type=Path, help='existing scratch directory')
    parser.add_argument('--sdk', type=Path, default=os.environ.get('MHGU_RELINK_SDK'))
    args = parser.parse_args()
    if not args.sdk or not (args.sdk / 'runtime/mod_native.h').is_file():
        parser.error('Set --sdk or MHGU_RELINK_SDK to the Relink SDK root')
    with tempfile.TemporaryDirectory(dir=args.work.resolve(), prefix='sunbreak-tests-') as work:
        exe = Path(work) / ('core_test.exe' if os.name == 'nt' else 'core_test')
        env = dict(os.environ, TMPDIR=work, TEMP=work, TMP=work)
        for test_unlock in (0, 1):
            subprocess.run([os.environ.get('CC', 'gcc'), '-std=c11', '-Wall', '-Wextra',
                            '-Werror', '-O2', f'-DSB_TEST_UNLOCK={test_unlock}', '-I', str(args.sdk.resolve() / 'runtime'),
                            '-I', str(HERE.parent / 'include'), str(HERE / 'core_test.c'),
                            '-lm', '-o', str(exe)], cwd=work, env=env, check=True)
            subprocess.run([str(exe)], cwd=work, env=env, check=True)


if __name__ == '__main__':
    main()
