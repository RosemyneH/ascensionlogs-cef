$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$CefDir = Join-Path $Root "third_party\cef"
$CefVersion = if ($env:CEF_VERSION) { $env:CEF_VERSION } else { "148.0.9+g0d9d52a+chromium-148.0.7778.180" }
$Archive = "cef_binary_${CefVersion}_windows64.tar.bz2"
$Encoded = [uri]::EscapeDataString($Archive).Replace('%2b','%2B').Replace('%2B','%2B')
$Url = "https://cef-builds.spotifycdn.com/$($Archive -replace '\+','%2B')"
$Cache = Join-Path $Root "third_party\$Archive"

if (Test-Path (Join-Path $CefDir "CMakeLists.txt")) {
  Write-Host "CEF already present at $CefDir"
  exit 0
}

New-Item -ItemType Directory -Force -Path (Join-Path $Root "third_party") | Out-Null
Write-Host "Downloading CEF $CefVersion..."
Invoke-WebRequest -Uri $Url -OutFile $Cache
Write-Host "Extracting..."
if (Test-Path $CefDir) { Remove-Item -Recurse -Force $CefDir }
New-Item -ItemType Directory -Force -Path $CefDir | Out-Null
tar -xjf $Cache -C $CefDir --strip-components=1
Write-Host "CEF ready: $CefDir"
