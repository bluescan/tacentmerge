@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cmake --build d:\GitHub\tacentmerge\Build --target tacentmerge -j 8 > C:\ClinePads\ScratchPad\build_t20.log 2>&1
echo DONE %ERRORLEVEL% >> C:\ClinePads\ScratchPad\build_t20.log


