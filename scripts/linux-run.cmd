@echo off
rem Run linux-build.sh in Docker; start through lab-run.ps1 with
rem   -OnStop "docker rm -f crlinux & docker desktop stop"
rem so Docker stops when the run ends or Claude closes. Docker AutoStart stays off.
docker desktop start --timeout 600 || exit /b 1
rem Containers that start with Docker (e.g. benchly's) are stopped, data kept: the VM has 2 GB.
for /f %%i in ('docker ps -q') do docker stop %%i
docker volume create crsrc
docker rm -f crlinux 2>nul
docker run -i --name crlinux -v crsrc:/cr ubuntu:22.04 bash -s < "%~dp0linux-build.sh"
