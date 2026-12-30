# Run the staged Windows game from a different directory and close only its own window.
param([Parameter(Mandatory)][string]$Folder)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $Folder).Path
$exe = Join-Path $root 'can-you-survive.exe'
if ((Get-ChildItem -LiteralPath $root -Recurse -Filter '*.exe').Count -ne 1 -or
    (Get-ChildItem -LiteralPath $root -Recurse -Filter '*.dll').Count) {
    throw 'Expected one standalone executable and no private DLLs.'
}
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$dumpbin = & $vswhere -prerelease -latest -products '*' -find 'VC\Tools\MSVC\*\bin\Hostx64\x64\dumpbin.exe' | Select-Object -First 1
if (!$dumpbin) { throw 'MSVC dumpbin was not found.' }
$imports = & $dumpbin /dependents $exe
if ($LASTEXITCODE -or !($imports -match 'KERNEL32.dll') -or
    ($imports -match '(MSVCP|VCRUNTIME|ucrtbased|sfml-|openal32)')) {
    throw "Unexpected runtime dependency. $imports"
}
$imports | Select-String '\.dll'

Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class GameWindow {
    delegate bool Callback(IntPtr window, IntPtr context);
    [DllImport("user32.dll")] static extern bool EnumWindows(Callback callback, IntPtr context);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, out uint id);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr window, StringBuilder title, int size);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr window, StringBuilder name, int size);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr window, uint message, IntPtr w, IntPtr l);
    public static IntPtr Find(int pid) {
        IntPtr found = IntPtr.Zero;
        EnumWindows((window, unused) => {
            uint owner;
            GetWindowThreadProcessId(window, out owner);
            if (owner != pid) return true;
            StringBuilder title = new StringBuilder(128), name = new StringBuilder(128);
            GetWindowText(window, title, 128);
            GetClassName(window, name, 128);
            if (title.ToString() != "Can You Survive?" || name.ToString() == "#32770") return true;
            found = window;
            return false;
        }, IntPtr.Zero);
        return found;
    }
}
'@
$game = Start-Process -FilePath $exe -WorkingDirectory $env:TEMP -PassThru -WindowStyle Hidden
try {
    for ($i = 0; $i -lt 100 -and !$game.HasExited; $i++) {
        $handle = [GameWindow]::Find($game.Id)
        if ($handle -ne [IntPtr]::Zero) { break }
        Start-Sleep -Milliseconds 100
    }
    if ($game.HasExited -or !$handle) { throw 'No game window appeared within ten seconds.' }
    Start-Sleep -Milliseconds 400
    if (![GameWindow]::PostMessage($handle, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) -or
        !$game.WaitForExit(5000) -or $game.ExitCode -ne 0) { throw 'Window close failed.' }
    Write-Output 'Package launched outside its own folder and handled WM_CLOSE.'
} finally {
    if (!$game.HasExited) { $game.Kill($true) }
    $game.Dispose()
}
