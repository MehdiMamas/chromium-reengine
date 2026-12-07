# Lab runner (foundation.md "Platform"): runs one command hidden, at below-normal priority,
# inside a Windows job object that kills the whole process tree when this runner exits.
# The runner exits when the Claude app closes, so closing Claude stops every run.
# Home-made because Windows ships no CLI for job objects; ~40 lines of P/Invoke.
# Usage: lab-run.ps1 -Log C:\cr\logs\x.log -Command 'gclient sync ...'
# -OnStop runs once this runner ends for any reason (done, Claude closed, killed), for work outside
# the job object (a Docker container, Docker itself). A detached hidden watcher runs it, because
# closing Claude closes the console and kills this runner before it could clean up itself.
param([Parameter(Mandatory)][string]$Log, [Parameter(Mandatory)][string]$Command, [string]$OnStop)
$ErrorActionPreference = 'Stop'

Add-Type @'
using System; using System.Runtime.InteropServices;
public static class LabJob {
  [StructLayout(LayoutKind.Sequential)] struct Basic { public long a, b; public uint LimitFlags; public UIntPtr minWs, maxWs; public uint procs; public UIntPtr affinity; public uint PriorityClass, sched; }
  [StructLayout(LayoutKind.Sequential)] struct Io { public ulong r, w, o, rb, wb, ob; }
  [StructLayout(LayoutKind.Sequential)] struct Ext { public Basic B; public Io I; public UIntPtr pm, jm, ppm, pjm; }
  [DllImport("kernel32", SetLastError=true)] static extern IntPtr CreateJobObject(IntPtr a, string n);
  [DllImport("kernel32", SetLastError=true)] static extern bool SetInformationJobObject(IntPtr j, int c, ref Ext i, int l);
  [DllImport("kernel32", SetLastError=true)] static extern bool AssignProcessToJobObject(IntPtr j, IntPtr p);
  public static IntPtr Job;
  public static void Enter(IntPtr self) {
    Job = CreateJobObject(IntPtr.Zero, null);
    var e = new Ext(); e.B.LimitFlags = 0x2000 | 0x20; e.B.PriorityClass = 0x4000; // KILL_ON_JOB_CLOSE | PRIORITY_CLASS, BELOW_NORMAL
    if (!SetInformationJobObject(Job, 9, ref e, Marshal.SizeOf(e))) throw new Exception("SetInformationJobObject " + Marshal.GetLastWin32Error());
    if (!AssignProcessToJobObject(Job, self)) throw new Exception("AssignProcessToJobObject " + Marshal.GetLastWin32Error());
  }
}
'@
[LabJob]::Enter([System.Diagnostics.Process]::GetCurrentProcess().Handle)

# Find the Claude app among our ancestors.
$claude = $null; $id = $PID
while ($id) {
  $p = Get-CimInstance Win32_Process -Filter "ProcessId=$id"
  if (-not $p) { break }
  if ($p.Name -like 'claude*') { $claude = Get-Process -Id $id -ErrorAction SilentlyContinue }
  $id = $p.ParentProcessId
}
if (-not $claude) { throw 'Claude app not found among parents; refusing to run unbound' }

New-Item -ItemType Directory -Force (Split-Path $Log) | Out-Null
"[$(Get-Date -Format s)] start: $Command (bound to $($claude.Name) $($claude.Id))" | Add-Content $Log
if ($OnStop) {
  # Started through WMI so it is outside our job and console; hidden; exits right after cleanup.
  $w = "Wait-Process -Id $PID; Add-Content '$Log' ""[`$(Get-Date -Format s)] cleanup: $($OnStop -replace '"','`"')""; cmd.exe /d /c '($($OnStop -replace "'","''")) >> ""$Log"" 2>&1'"
  $si = New-CimInstance -ClassName Win32_ProcessStartup -ClientOnly -Property @{ ShowWindow = [uint16]0 }
  $null = Invoke-CimMethod Win32_Process -MethodName Create -Arguments @{ ProcessStartupInformation = $si
    CommandLine = "powershell.exe -NoProfile -WindowStyle Hidden -EncodedCommand $([Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($w)))" }
}
$proc = Start-Process cmd.exe -ArgumentList '/d', '/c', "($Command) >> `"$Log`" 2>&1" -NoNewWindow -PassThru
$null = $proc.Handle  # cache the handle so ExitCode is readable
while (-not $proc.WaitForExit(10000)) {
  if ($claude.HasExited) {
    "[$(Get-Date -Format s)] Claude closed: stopping" | Add-Content $Log
    exit 2
  }
}
"[$(Get-Date -Format s)] exit $($proc.ExitCode)" | Add-Content $Log
exit $proc.ExitCode
