@echo off
rem Control build (C++ only) on the Dev Drive; plan: docs/plans/foundation.md Phase 2.
rem Usage (through lab-run.ps1): build.cmd <out-dir-name> <targets...>
rem RAM is tight on this desktop, so: component build, low symbols, one link at a time, few jobs.
set PATH=R:\cr\depot_tools;%PATH%
set DEPOT_TOOLS_WIN_TOOLCHAIN=0
cd /d R:\cr\src || exit /b 1
set OUT=out\%1
if not exist %OUT%\args.gn (
  mkdir %OUT%
  (
    echo is_debug = false
    echo is_component_build = true
    echo symbol_level = 1
    echo blink_symbol_level = 0
    echo v8_symbol_level = 0
    echo enable_nacl = false
    echo concurrent_links = 1
  ) > %OUT%\args.gn
)
call gn gen %OUT% || exit /b 1
shift
set TARGETS=
:next
if "%1"=="" goto run
set TARGETS=%TARGETS% %1
shift
goto next
:run
call autoninja -C %OUT% -j 6 %TARGETS%
