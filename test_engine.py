"""Run after compilation. Tests the actual C++ command interface."""
import json
import os
from pathlib import Path
import subprocess

from build_engine import build
temporary, exe, env = build()
p = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, cwd=exe.parent, env=env)
def c(cmd):
    p.stdin.write(cmd + '\n'); p.stdin.flush()
    return json.loads(p.stdout.readline())
try:
    s = c('state'); assert s['capacity'] == 430 and s['utilization'] == 0
    for i in range(1, 5): assert c('request normal 10 1')['assigned'] == i
    assert c('strategy least')['strategy'] == 'Least Loaded'
    assert c('request bulk 10 3')['assigned'] == 2
    assert c('request normal 999 1')['rejected'] == 1
    assert c('release 2 20')['servers'][1]['load'] == 20
    assert not c('release 2 999')['ok']
    assert c('add high 5 100')['capacity'] == 555
    assert not c('add high 5 100')['ok']
    assert c('reset')['accepted'] == 0
    for work in [100, 150, 80, 100]: assert c(f'request normal {work} 1')['ok']
    assert c('state')['utilization'] == 100
    assert c('release 2 10')['ok']
    assert c('priority on')['priorityEnabled']
    assert c('request normal 5 1')['priorityRejected'] == 1
    assert c('request priority 5 5')['ok']
    assert c('reset')['priorityRejected'] == 0
    print('PASS: all 23 scenario assertions')
finally:
    p.stdin.write('exit\n'); p.stdin.flush(); p.wait()
    temporary.cleanup()
