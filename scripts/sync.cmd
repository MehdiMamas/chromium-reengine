@echo off
rem Phase 2 checkout at the pinned stable tag; plan: docs/plans/foundation.md
set PATH=C:\cr\depot_tools;%PATH%
set DEPOT_TOOLS_WIN_TOOLCHAIN=0
set GIT_CONFIG_COUNT=2
set GIT_CONFIG_KEY_0=core.autocrlf
set GIT_CONFIG_VALUE_0=false
set GIT_CONFIG_KEY_1=core.filemode
set GIT_CONFIG_VALUE_1=false
cd /d C:\cr
call gclient sync --revision src@refs/tags/159.0.8154.59 --no-history -j 8
