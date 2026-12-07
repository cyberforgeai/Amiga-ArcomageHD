"""Wasabi through a shared 180,000 byte/s paced TCP relay (both directions).

No bulk Amiga operation in this project should bypass this wrapper.
Uses WASABI_KEY from the environment or the Windows user environment registry.
"""
import asyncio
import os
import sys
import time
from pathlib import Path

RATE = 180000  # 20 kB/s reserve below the user's 200 kB/s TCP/IP ceiling
ROOT = Path(__file__).resolve().parents[1]

async def main():
    lock=asyncio.Lock()
    deadline=time.monotonic()
    transferred=0
    async def pace(n):
        nonlocal deadline,transferred
        async with lock:
            deadline=max(deadline,time.monotonic())+n/RATE
            await asyncio.sleep(max(0,deadline-time.monotonic()))
            transferred+=n
    async def forward(reader,writer):
        try:
            while data:=await reader.read(1024):
                await pace(len(data));writer.write(data);await writer.drain()
        except (ConnectionError,asyncio.CancelledError): pass
        finally:
            writer.close()
    async def relay(reader,writer):
        try:
            rr,ww=await asyncio.open_connection(os.environ.get('AMIGA_HOST','192.168.88.173'),1234)
            await asyncio.gather(forward(reader,ww),forward(rr,writer))
        except ConnectionError: writer.close()
    env=os.environ.copy()
    if not env.get('WASABI_KEY'):
        import winreg
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER,'Environment') as key:
            env['WASABI_KEY']=winreg.QueryValueEx(key,'WASABI_KEY')[0]
    binary=env.get('WASABI_EXE',r'F:\AI\CYBRASYNTH\tools\wasabi\wasabi-windows-x64.exe')
    server=await asyncio.start_server(relay,'127.0.0.1',0)
    port=server.sockets[0].getsockname()[1]
    async def call(args):
        proc=await asyncio.create_subprocess_exec(binary,'--host','127.0.0.1','--port',str(port),'--silence','40',*args,env=env,cwd=ROOT)
        rc=await proc.wait()
        if rc: raise SystemExit(rc)
    async with server:
        if sys.argv[1:2] in (['--deploy'],['--update'],['--visuals']):
            if sys.argv[1]=='--deploy':
                await call(['mkdir','Work:ArcomageHD'])
                await call(['mkdir','Work:ArcomageHD/Data'])
            for path in sorted((ROOT/'dist/ArcomageHD').rglob('*')):
                if path.is_file() and path.suffix not in ('.log','.sav'):
                    if sys.argv[1]=='--visuals' and path.name!='ArcomageHD' and not path.name.endswith('2.bin') and path.name!='manifest.json':continue
                    await call(['put',str(path),'Work:ArcomageHD/'+path.relative_to(ROOT/'dist/ArcomageHD').as_posix()])
        else: await call(sys.argv[1:])
    print(f'Paced relay: {transferred} application bytes; aggregate ceiling {RATE} B/s',file=sys.stderr)

if __name__=='__main__': asyncio.run(main())
