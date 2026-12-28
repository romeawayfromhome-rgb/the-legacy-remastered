# Forbidden Realms v0.3.6 unattended import+build+package+test on Randy.
# Author/vision: Alexander Lerbakken. Coordinator: Clifford. Dec 27 2026.
$d="C:\Users\legen\Desktop\Clifford-Work\ForbiddenRealmsUE"
$collect="$d\collect-v059"
New-Item -ItemType Directory -Force $collect | Out-Null
Remove-Item "$collect\DONE.txt" -Force -ErrorAction SilentlyContinue
$log="$collect\v059-run.log"
"V059 RUN START $(Get-Date -Format o)" | Set-Content $log
Select-String -Path "$d\Source\ForbiddenRealms\FRGame.cpp" -Pattern 'VERSION = ' | Select-Object -First 1 | ForEach-Object { "SOURCE $($_.Line.Trim())" | Add-Content $log }
$ue="C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
& "$ue" "$d\ForbiddenRealms.uproject" -run=pythonscript -script="$d\make_beam_material_v049.py" -unattended -nopause > "$collect\beam-material-v059.log" 2>&1
"BEAM_MATERIAL_EXIT=$LASTEXITCODE" | Add-Content $log
Select-String -Path "$collect\beam-material-v059.log" -Pattern 'BEAM_MATERIAL_DONE|FR047|Error' | Select-Object -Last 5 | ForEach-Object { $_.Line.Trim() | Add-Content $log }
# SINGLE-INSTANCE LOCK (Alexander Dec 27: ~13 instances near crash)
$existing=@(Get-Process ForbiddenRealms -ErrorAction SilentlyContinue)
"INSTANCE_CHECK_BEFORE count=$($existing.Count) ids=$($existing.Id -join ',')" | Add-Content $log
if($existing.Count -gt 0){ $existing | Stop-Process -Force -ErrorAction SilentlyContinue; Start-Sleep 3; "INSTANCE_KILLED_BEFORE count=$($existing.Count)" | Add-Content $log }
# 2 compile
& cmd /c "`"$d\build.bat`" > `"$collect\build-v059.log`" 2>&1"
"BUILD_WRAPPER_EXIT=$LASTEXITCODE" | Add-Content $log
Select-String -Path "$collect\build-v059.log" -Pattern 'BUILD_EXIT|error|Error' | Select-Object -Last 10 | ForEach-Object { $_.Line.Trim() | Add-Content $log }
# 3 package
& cmd /c "`"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat`" BuildCookRun -project=`"$d\ForbiddenRealms.uproject`" -noP4 -platform=Win64 -clientconfig=Development -cook -build -stage -pak -archive -archivedirectory=`"$d\Packaged059`" -map=/Engine/Maps/Entry -NoUBA > `"$collect\package-v059.log`" 2>&1"
"PACKAGE_WRAPPER_EXIT=$LASTEXITCODE" | Add-Content $log
Select-String -Path "$collect\package-v059.log" -Pattern 'PACKAGE_EXIT|BUILD SUCCESSFUL|BUILD FAILED' | Select-Object -Last 5 | ForEach-Object { $_.Line.Trim() | Add-Content $log }
$exe="$d\Packaged059\Windows\ForbiddenRealms.exe"
if(Test-Path $exe){ $e=Get-Item $exe; "EXE $($e.Length) $($e.LastWriteTime.ToString('o'))" | Add-Content $log }
# 4 test
$saved="$d\Packaged059\Windows\ForbiddenRealms\Saved"
Remove-Item "$saved\Screenshots\fr-*.png" -Force -ErrorAction SilentlyContinue
$pre=@(Get-Process ForbiddenRealms -ErrorAction SilentlyContinue); "INSTANCE_CHECK_PRELAUNCH count=$($pre.Count)" | Add-Content $log; if($pre.Count -gt 0){ $pre | Stop-Process -Force; Start-Sleep 2 }
$p=Start-Process -FilePath $exe -ArgumentList "-windowed","-ResX=1600","-ResY=900","-FRTest","-log" -WorkingDirectory "$d\Packaged059\Windows" -PassThru
"TEST_PID=$($p.Id) started $(Get-Date -Format o)" | Add-Content $log
Start-Sleep -Seconds 75
Get-Process ForbiddenRealms -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue; "TEST_KILLED_BY_NAME_AFTER_75S launcher+child" | Add-Content $log; Start-Sleep 2; "INSTANCE_CHECK_AFTER count=$(@(Get-Process ForbiddenRealms -ErrorAction SilentlyContinue).Count)" | Add-Content $log
Start-Sleep -Seconds 3
Copy-Item "$saved\Screenshots\fr-*.png" $collect -Force -ErrorAction SilentlyContinue
Copy-Item "$saved\ForbiddenRealms.log" $collect -Force -ErrorAction SilentlyContinue
if(Test-Path "$collect\ForbiddenRealms.log"){
  Select-String -Path "$collect\ForbiddenRealms.log" -Pattern 'STORE|CLASS|TEST DONE|ENV MISSING|PASSABLE SWEEP|PASSABLE|TWINSTICK|SPAWNERS DESTROYED|LEVEL PASSABLE|Spawner' | Select-Object -Last 30 | ForEach-Object { $_.Line.Trim() | Add-Content $log }
}
Get-ChildItem $collect -File | ForEach-Object { "COLLECT $($_.Name) $($_.Length)" | Add-Content $log }
"V059 RUN DONE $(Get-Date -Format o)" | Add-Content $log
"DONE $(Get-Date -Format o)" | Set-Content "$collect\DONE.txt"
