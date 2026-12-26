@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cmake --build d:\GitHub\tacentmerge\Build --target tacentmerge -j 8 > C:\ClinePads\Task20261225_TacentMerge\build.log 2>&1
echo %ERRORLEVEL% > C:\ClinePads\Task20261225_TacentMerge\build.done

