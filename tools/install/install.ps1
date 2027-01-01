# Install PlussII on Windows and make `pluss` a command:
#
#     irm https://plussii.com/install.ps1 | iex
#
# Before it, $env:PLUSS_CHANNEL chooses "steady" or "transient", and $env:PLUSS_INSTALL_DIR a folder to put it in
# instead of ~\.pluss. The download is checked against the release's checksums, unpacked into <folder>\sdk\<channel>,
# and set up with `pluss setup`. Running it again replaces that copy
# with the newest one. `pluss setup --remove` undoes the PATH.

# All of it is inside a function called at the end, and it never calls exit: `iex` runs it in the user's own window.
function Install-PlussII {
  $ErrorActionPreference = 'Stop'
  $ProgressPreference = 'SilentlyContinue'  # the progress bar makes Windows PowerShell downloads many times slower
  [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12

  $steadyUrl = 'https://github.com/plussible/PlussII/releases/latest/download'
  $transientUrl = 'https://github.com/plussible/PlussII/releases/download/transient'
  $system = 'Windows-AMD64'
  if ($env:PROCESSOR_ARCHITECTURE -notin 'AMD64', 'ARM64') {
    throw "PlussII install: there is no download for $env:PROCESSOR_ARCHITECTURE; see https://plussii.com/download"
  }
  function Read-Sums($url) {
    $answer = (Invoke-WebRequest -UseBasicParsing -Uri "$url/SHA256SUMS.txt").Content
    if ($answer -is [byte[]]) { $answer = [Text.Encoding]::UTF8.GetString($answer) }
    $answer -split "`r?`n"
  }

  $channel = $env:PLUSS_CHANNEL
  if ($channel -ne 'transient') {
    $sums = Read-Sums $steadyUrl
    $version = $sums | ForEach-Object { if ($_ -match " plussii-cpp-([0-9][0-9.]*)-$system\.zip$") { $Matches[1] } } | Select-Object -First 1
    # The first release whose pluss has `setup`; until a Steady release reaches it, the Transient build is installed.
    if ($channel -eq 'steady' -or ($version -and [version]$version -ge [version]'0.0.7')) {
      $channel = 'steady'
      $url = $steadyUrl
    } else {
      $channel = 'transient'
      Write-Host "The latest Steady release has no 'pluss setup' yet, so the Transient build is installed."
    }
  }
  if ($channel -eq 'transient') {
    $url = $transientUrl
    $sums = Read-Sums $url
  }

  $line = $sums | Where-Object { $_ -match " plussii-cpp-([0-9][0-9.]*|transient)-$system\.zip$" } | Select-Object -First 1
  if (-not $line) { throw "PlussII install: the $channel release has no download for $system" }
  $expected, $file = $line -split '\s+', 2

  $root = Join-Path $env:USERPROFILE '.pluss'
  $setupDir = @()
  if ($env:PLUSS_INSTALL_DIR) {
    $root = (New-Item -ItemType Directory -Force -Path $env:PLUSS_INSTALL_DIR).FullName
    $setupDir = '--dir', $root
  }
  $sdks = Join-Path $root 'sdk'
  $work = Join-Path $sdks ".incoming-$PID"
  New-Item -ItemType Directory -Force -Path $work | Out-Null
  try {
    Write-Host "Downloading $file ..."
    $zip = Join-Path $work $file
    Invoke-WebRequest -UseBasicParsing -Uri "$url/$file" -OutFile $zip
    if ((Get-FileHash $zip -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expected) {
      throw 'PlussII install: the download does not match its checksum; try again'
    }
    $unpacked = Join-Path $work 'unpacked'
    Expand-Archive -Path $zip -DestinationPath $unpacked
    $folders = @(Get-ChildItem $unpacked -Directory)
    if ($folders.Count -ne 1 -or -not (Test-Path (Join-Path $folders[0].FullName 'bin\pluss.exe'))) {
      throw 'PlussII install: the download is not laid out as expected'
    }

    $target = Join-Path $sdks $channel
    if (Test-Path $target) {
      try { Move-Item $target (Join-Path $work 'previous') }
      catch { throw "PlussII install: $target is in use (a running program or notebook); close it and run this again" }
    }
    Move-Item $folders[0].FullName $target
    Write-Host "Installed in $target"
  } finally {
    Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
  }

  $pluss = Join-Path $target 'bin\pluss.exe'
  if ($env:PLUSS_NO_PATH) { $setupDir += '--no-path' }
  & $pluss setup @setupDir
  if ($LASTEXITCODE -ne 0) { throw 'PlussII install: pluss setup failed' }
  if (-not $env:PLUSS_NO_PATH) {
    $env:Path = (Join-Path $root 'bin') + ';' + $env:Path  # this window can use it at once
    Write-Host 'This window can use pluss already.'
  }
}

Install-PlussII
