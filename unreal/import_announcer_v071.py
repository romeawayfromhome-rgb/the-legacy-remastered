import unreal, os
# Forbidden Realms v0.7.1: import 63 announcer WAVs as SoundWave assets.
# Legendary Godking author/vision; Clifford coordinator/co-author. Dec 28 2026.
BASE=r"C:\Users\legen\Desktop\Clifford-Work\ForbiddenRealmsUE"
SRC=os.path.join(BASE,"Content","ForbiddenRealms","Audio")
DEST="/Game/ForbiddenRealms/Audio"
tools=unreal.AssetToolsHelpers.get_asset_tools()
ok=0; fail=[]
for f in sorted(os.listdir(SRC)):
    if not f.lower().endswith(".wav"): continue
    name=os.path.splitext(f)[0]
    task=unreal.AssetImportTask()
    task.filename=os.path.join(SRC,f); task.destination_path=DEST; task.destination_name=name
    task.automated=True; task.replace_existing=True; task.save=True
    tools.import_asset_tasks([task])
    a=unreal.load_asset(DEST+"/"+name)
    if a and isinstance(a, unreal.SoundWave):
        ok+=1
    else:
        fail.append(name)
unreal.log("[FR071] announcer imported %d fail %s"%(ok,",".join(fail)))
print("FR071_ANNOUNCER_IMPORTED=%d FAIL=%d"%(ok,len(fail)))
