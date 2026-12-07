# One-time admin setup for Phase 2 (plan: docs/plans/foundation.md, approved "A").
# 1. Dev Drive: a growable 250 GB VHDX on C: (cap from the plan), formatted ReFS Dev Drive as R:, remounted at boot.
# 2. Visual Studio 2026: adds MFC/ATL and Windows SDK 10.0.28000 (what Chromium's docs/windows_build_instructions.md requires at tag 159.0.8154.59).
# Log: C:\DevDrives\setup-admin.log
#Requires -RunAsAdministrator
$ErrorActionPreference = 'Stop'
$dir = 'C:\DevDrives'; $vhd = "$dir\chromium.vhdx"; $letter = 'R'
New-Item -ItemType Directory -Force $dir | Out-Null
Start-Transcript "$dir\setup-admin.log" -Append

if (-not (Test-Path "${letter}:\")) {
  if (Get-PSDrive -Name $letter -ErrorAction SilentlyContinue) { throw "Drive $letter is taken" }
  if (-not (Test-Path $vhd)) {
    # diskpart is built in; New-VHD needs Hyper-V.
    "create vdisk file=`"$vhd`" maximum=256000 type=expandable" | Set-Content "$dir\mk.txt" -Encoding ascii
    diskpart /s "$dir\mk.txt"
  }
  $disk = Mount-DiskImage -ImagePath $vhd -PassThru | Get-Disk
  if ($disk.PartitionStyle -eq 'RAW') {
    Initialize-Disk -Number $disk.Number -PartitionStyle GPT
    New-Partition -DiskNumber $disk.Number -UseMaximumSize -DriveLetter $letter | Out-Null
    Format-Volume -DriveLetter $letter -DevDrive -FileSystem ReFS -NewFileSystemLabel chromium -Confirm:$false
  }
}
# Remount at every boot, hidden, as SYSTEM.
$act = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument "-NoProfile -WindowStyle Hidden -Command `"Mount-DiskImage -ImagePath '$vhd' -ErrorAction SilentlyContinue`""
Register-ScheduledTask -TaskName 'Mount chromium Dev Drive' -Action $act -Trigger (New-ScheduledTaskTrigger -AtStartup) -User SYSTEM -RunLevel Highest -Force | Out-Null
fsutil devdrv query "${letter}:"

$setup = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\setup.exe"
$vsPath = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
Start-Process $setup -Wait -ArgumentList @('modify', '--installPath', "`"$vsPath`"",
  '--add', 'Microsoft.VisualStudio.Component.VC.ATLMFC',
  '--add', 'Microsoft.VisualStudio.Component.Windows11SDK.28000',
  '--includeRecommended', '--quiet', '--norestart')
'DONE'
Stop-Transcript
