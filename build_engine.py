"""Build the C++ engine in an isolated local directory; report compiler failures."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
SOURCES = ('main.cpp', 'edgeserver.cpp', 'request.cpp', 'loadbalancer.cpp', 'load_metrics.cpp')
HEADERS = ('edgeserver.h', 'request.h', 'loadbalancer.h', 'load_metrics.h')
LOG = ROOT / 'build.log'


def build():
    compiler = shutil.which('g++')
    if not compiler:
        raise RuntimeError('g++ not found on PATH.')
    compiler = str(Path(compiler).resolve())
    # Avoid building inside Downloads paths with spaces/parentheses, and avoid
    # stale or locked edgeflow.exe files left by earlier runs.
    temporary = tempfile.TemporaryDirectory(prefix='edgeflow_')
    folder = Path(temporary.name).resolve()
    env = os.environ.copy()
    env['PATH'] = str(Path(compiler).parent) + os.pathsep + env.get('PATH', '')
    env['TMP'] = env['TEMP'] = env['TMPDIR'] = str(folder)
    exe = folder / ('edgeflow.exe' if os.name == 'nt' else 'edgeflow')
    with LOG.open('w', encoding='utf-8') as log:
        def report(message):
            print(message, flush=True)
            log.write(message + '\n'); log.flush()

        def run(args, label):
            report(label + '\n  ' + subprocess.list2cmdline(args))
            p = subprocess.run(args, cwd=folder, env=env, stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, text=True, errors='replace')
            if p.stdout.strip(): report(p.stdout.rstrip())
            report('  Exit code: ' + str(p.returncode))
            if p.returncode:
                # GCC sometimes fails without a normal diagnostic; repeat only
                # the failed stage with verbose driver output for investigation.
                if args[0] == compiler and not p.stdout.strip():
                    verbose = subprocess.run([compiler, '-v', *args[1:]], cwd=folder, env=env,
                                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                             text=True, errors='replace')
                    report('Verbose diagnostic:\n' + verbose.stdout)
                    if verbose.returncode == 0: return
                raise RuntimeError(label + ' failed. See build.log for details.')

        try:
            report('Compiler: ' + compiler)
            report('Clean build directory: ' + str(folder))
            for name in SOURCES + HEADERS:
                shutil.copyfile(ROOT / name, folder / name)
            run([compiler, '--version'], 'Checking compiler')
            objects = []
            for name in SOURCES:
                obj = Path(name).with_suffix('.o').name
                run([compiler, '-std=c++17', '-Wall', '-Wextra', '-O0', '-c', name, '-o', obj], 'Compiling ' + name)
                objects.append(obj)
            run([compiler, *objects, '-o', exe.name], 'Linking EdgeFlow')
            if not exe.is_file(): raise RuntimeError('Compiler did not produce an executable.')
            # Ensure the engine can actually launch and produce its expected JSON.
            p = subprocess.run([str(exe)], input='state\nexit\n', cwd=folder, env=env,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                               encoding='utf-8', errors='replace', timeout=15)
            if p.returncode != 0:
                report('Engine startup failed: exit ' + str(p.returncode) + '\n' + p.stderr)
                raise RuntimeError('Engine could not start. See build.log.')
            state = json.loads(p.stdout.splitlines()[0])
            if state.get('capacity') != 430 or len(state.get('servers', [])) != 4:
                raise RuntimeError('Engine startup returned unexpected state.')
            report('PASS: compiler, linker, and engine startup.')
        except Exception as error:
            report('BUILD ERROR: ' + str(error))
            temporary.cleanup()
            raise
    return temporary, exe, env
