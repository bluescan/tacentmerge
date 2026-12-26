@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
set SRC=d:\GitHub\tacentmerge
set OUT=d:\GitHub\tacentmerge\BuildDbg
if not exist "%OUT%" mkdir "%OUT%"
cmake -S "%SRC%" -B "%OUT%" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo > C:\ClinePads\Task20261225_TacentMerge\dbgconfigure.log 2>&1
if errorlevel 1 (
    echo CONFIGURE_FAIL > C:\ClinePads\Task20261225_TacentMerge\dbgdone.txt
    goto :eof
)
cmake --build "%OUT%" --target tacentmerge > C:\ClinePads\Task20261225_TacentMerge\dbgbuild.log 2>&1
if errorlevel 1 (
    echo BUILD_FAIL > C:\ClinePads\Task20261225_TacentMerge\dbgdone.txt
) else (
    echo BUILD_OK > C:\ClinePads\Task20261225_TacentMerge\dbgdone.txt
)
