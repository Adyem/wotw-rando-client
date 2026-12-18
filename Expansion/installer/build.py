"""Build the Windows installer from an explicit list of deliverables, never game files or profiles."""
from pathlib import Path
import json
import os
import hashlib
import subprocess
import zipfile
import ctypes
from xml.etree import ElementTree


def verify_user_launch(path):
    """Read the executable's own manifest, ignoring any nested installer payload."""
    api = ctypes.WinDLL('kernel32', use_last_error=True)
    ptr = ctypes.c_void_p
    api.LoadLibraryExW.argtypes = [ctypes.c_wchar_p, ptr, ctypes.c_uint]
    api.LoadLibraryExW.restype = ptr
    api.FindResourceW.argtypes = [ptr, ptr, ptr]
    api.FindResourceW.restype = ptr
    api.LoadResource.argtypes = [ptr, ptr]
    api.LoadResource.restype = ptr
    api.LockResource.argtypes = [ptr]
    api.LockResource.restype = ptr
    api.SizeofResource.argtypes = [ptr, ptr]
    api.SizeofResource.restype = ctypes.c_uint
    api.FreeLibrary.argtypes = [ptr]
    module = api.LoadLibraryExW(str(path), None, 2)  # LOAD_LIBRARY_AS_DATAFILE
    if not module:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        resource = api.FindResourceW(module, 1, 24)  # application manifest
        if not resource:
            raise ValueError(f'Missing application manifest in {path.name}')
        data = api.LoadResource(module, resource)
        address = api.LockResource(data) if data else None
        if not address:
            raise ctypes.WinError(ctypes.get_last_error())
        xml = ElementTree.fromstring(ctypes.string_at(address, api.SizeofResource(module, resource)))
        levels = xml.findall('.//{*}requestedExecutionLevel')
        if len(levels) != 1 or levels[0].get('level') != 'asInvoker' or levels[0].get('uiAccess') != 'false':
            raise ValueError(f'{path.name} must run with normal user permissions')
    finally:
        api.FreeLibrary(module)

root = Path(__file__).resolve().parents[1]
output = root / 'build' / 'packaging'
output.mkdir(exist_ok=True, parents=True)
runtime = root / 'build/unified/runtime'
files = {name: root/name for name in ('Play.ps1', 'Runtime.ps1', 'StageWorld.ps1', 'SteamLaunch.ps1',
                                      'CampaignRoute.ps1','Ember.json','Launch.cmd','Updates.ps1')}
for name in ('GenesisEvents.exe','Modloader.dll','GenesisPractice.dll','Core.dll','Randomizer.dll',
             'winhttp.dll','modloader_config.json','skills.json','Moonwell.png','Expansion.dll'):
    files['build/unified/runtime/'+name]=runtime/name
for name in ('keyboard_bindings.json','controller_bindings.json'):
    files['tools/'+name]=root.parent/'resources'/name
files['notices/Genesis-MIT.txt']=root.parent/'LICENSE'
files['notices/Dependencies.txt']=root/'installer/Dependencies.txt'
for package in (root/'build/client-deps/x64-windows-static-md/share').glob('*/copyright'):
    files['notices/'+package.parent.name+'.txt']=package
if not all('notices/'+p+'.txt' in files for p in ('zeromq','cppzmq','nlohmann-json')):
    raise ValueError('Missing notices. Build the combined client with its dependencies first.')
version='0.1.0.2'
manifest={'version': version, 'files': {name: hashlib.sha256(path.read_bytes()).hexdigest() for name,path in files.items()}}
payload=output/'Genesis.zip'
with zipfile.ZipFile(payload,'w',zipfile.ZIP_DEFLATED) as z:
    for name,path in files.items():
        z.write(path,'app/'+name)
    z.writestr('app/Genesis.package.json',json.dumps(manifest,indent=2))
    z.write(root/'installer/Setup.ps1','Setup.ps1')
    z.write(root/'installer/Deployment.ps1','Deployment.ps1')
    z.write(root/'installer/SteamOption.ps1','SteamOption.ps1')
compiler=Path(os.environ['WINDIR'])/'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
exe=output/f'Genesis-{version}-Setup.exe'
subprocess.run([compiler,'/nologo','/target:winexe','/platform:x64','/optimize+',
                '/reference:System.IO.Compression.dll','/reference:System.IO.Compression.FileSystem.dll',
                '/resource:'+str(payload)+',Payload','/out:'+str(exe),root/'installer/Setup.cs'],check=True)
verify_user_launch(runtime/'GenesisEvents.exe')
verify_user_launch(exe)
print(exe,exe.stat().st_size,hashlib.sha256(exe.read_bytes()).hexdigest())
