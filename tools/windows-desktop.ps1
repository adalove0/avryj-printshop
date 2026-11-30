# Windows PowerShell 5.1. Run -InstallShortcuts once after the initial build.
param(
    [switch]$InstallShortcuts,
    [string]$MsysRoot = 'C:\msys64',
    [int]$WaitForProcessId = 0
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[System.Windows.Forms.Application]::EnableVisualStyles()
$repo = Split-Path -Parent $PSScriptRoot
$bundle = Join-Path $repo 'build\windows-release\portable\avryj-printshop'
$app = Join-Path $bundle 'avryj-printshop.exe'
$bash = Join-Path $MsysRoot 'usr\bin\bash.exe'
$title = 'Avryj Printshop'
function Show-Message([string]$message, [string]$icon = 'Information') {
    [void][System.Windows.Forms.MessageBox]::Show($message, $title, 'OK', $icon)
}
function New-Shortcut($path, $target, $arguments, $working, $icon) {
    if (Test-Path -LiteralPath $path -PathType Container) { throw "Shortcut path is a directory: $path. Move or rename it manually, then retry." }
    $link = (New-Object -ComObject WScript.Shell).CreateShortcut($path)
    $link.TargetPath = $target
    $link.Arguments = $arguments
    $link.WorkingDirectory = $working
    if ($icon) { $link.IconLocation = $icon }
    $link.Save()
}
if ($InstallShortcuts) {
    try {
        if (!(Test-Path -LiteralPath $app)) { throw 'Build the application first.' }
        if (!(Test-Path -LiteralPath $bash)) { throw "MSYS2 not found at $MsysRoot" }
        $desktop = [Environment]::GetFolderPath('DesktopDirectory')
        $powershell = Join-Path $PSHOME 'powershell.exe'
        $shortcutArgs = '-NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File "' + $PSCommandPath + '" -MsysRoot "' + $MsysRoot + '"'
        New-Shortcut (Join-Path $desktop 'avryj-printshop.lnk') $app '' $bundle $app
        New-Shortcut (Join-Path $desktop 'Update Printshop.lnk') $powershell $shortcutArgs $repo ''
        Show-Message 'Your Avryj Printshop and Update Printshop shortcuts are ready.'
    } catch { Show-Message $_.Exception.Message 'Error'; exit 1 }
    exit 0
}
# Prevent a second GUI update running concurrently in this Windows session.
$mutex = New-Object System.Threading.Mutex($false, 'Local\avryj-printshop-updater')
$locked = $false
$form = $null
$process = $null
try {
    try { $locked = $mutex.WaitOne(0) } catch [System.Threading.AbandonedMutexException] { $locked = $true }
    if (!$locked) { Show-Message 'An update is already running.'; exit 1 }
    if (!(Test-Path -LiteralPath $bash)) { throw "MSYS2 not found at $MsysRoot" }
    # An in-app handoff starts us before Qt exits. Wait for that process only;
    # never kill it or replace files while another copy is open.
    if ($WaitForProcessId -gt 0) {
        $caller = Get-Process -Id $WaitForProcessId -ErrorAction SilentlyContinue
        if ($caller) {
            if ($caller.ProcessName -ne 'avryj-printshop') { throw 'The update caller is not Printshop.' }
            try {
                if (!$caller.WaitForExit(30000)) { throw 'Printshop did not close. Close it and try again.' }
            } finally { $caller.Dispose() }
        }
    }
    if (Get-Process -Name 'avryj-printshop','avryj-printshop-cli' -ErrorAction SilentlyContinue) {
        Show-Message 'Please close Printshop, then open Update Printshop again.'
        exit 1
    }
    $logDir = Join-Path $repo 'build\update-logs'
    New-Item -ItemType Directory -Force -Path $logDir | Out-Null
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
    $stdout = Join-Path $logDir "$stamp-output.log"
    $stderr = Join-Path $logDir "$stamp-errors.log"
    $env:MSYSTEM = 'UCRT64'
    $env:CHERE_INVOKING = '1'
    $env:MSYS2_PATH_TYPE = 'minimal'
    $env:GIT_TERMINAL_PROMPT = '0'
    $form = New-Object System.Windows.Forms.Form
    $form.Text = 'Updating Printshop'
    $form.StartPosition = 'CenterScreen'
    $form.ClientSize = New-Object System.Drawing.Size(430, 115)
    $form.FormBorderStyle = 'FixedDialog'
    $form.MaximizeBox = $false
    $form.MinimizeBox = $false
    $label = New-Object System.Windows.Forms.Label
    $label.Text = "Checking for changes, building and testing...`r`nPlease keep Printshop closed during the update."
    $label.SetBounds(16, 16, 398, 44)
    $form.Controls.Add($label)
    $bar = New-Object System.Windows.Forms.ProgressBar
    $bar.Style = 'Marquee'
    $bar.MarqueeAnimationSpeed = 30
    $bar.SetBounds(16, 72, 398, 22)
    $form.Controls.Add($bar)
    $form.Add_FormClosing({ param($sender,$eventArgs) if ($process -and !$process.HasExited) { $eventArgs.Cancel = $true } })
    $process = Start-Process -FilePath $bash -ArgumentList '--login','-c','"bash tools/update-windows.sh"' `
        -WorkingDirectory $repo -WindowStyle Hidden -PassThru `
        -RedirectStandardOutput $stdout -RedirectStandardError $stderr
    [void]$process.Handle
    # Request foreground activation once. The initiating Qt process grants
    # foreground permission before exiting on an accepted in-app update.
    # Do not keep the progress window on top of unrelated applications.
    $form.ShowInTaskbar = $true
    $form.Add_Shown({
        param($sender, $eventArgs)
        $sender.BringToFront()
        $sender.Activate()
    })
    $form.Show()
    while (!$process.HasExited) {
        [System.Windows.Forms.Application]::DoEvents()
        Start-Sleep -Milliseconds 150
        $process.Refresh()
    }
    $process.WaitForExit()
    $form.Close()
    if ($process.ExitCode -ne 0) {
        $choice = [System.Windows.Forms.MessageBox]::Show("The update did not finish. Your previous build should still be available. Open the update logs to share with the maintainer?", $title, 'YesNo', 'Warning')
        if ($choice -eq 'Yes') { Start-Process explorer.exe -ArgumentList ('"' + $logDir + '"') }
        exit 1
    }
    if ($WaitForProcessId -gt 0) {
        Start-Process -FilePath $app -WorkingDirectory $bundle
    } else {
        $choice = [System.Windows.Forms.MessageBox]::Show('Printshop is up to date. Open it now?', $title, 'YesNo', 'Information')
        if ($choice -eq 'Yes') { Start-Process -FilePath $app -WorkingDirectory $bundle }
    }
} catch {
    Show-Message ("Update failed: " + $_.Exception.Message) 'Error'
    exit 1
} finally {
    if ($form) { $form.Dispose() }
    if ($process) { $process.Dispose() }
    if ($locked) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
