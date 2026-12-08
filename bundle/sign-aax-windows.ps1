# Signs plug-ins' Windows AAX with PACE's wraptool on this PC and attaches them to their releases. Pro Tools
# only loads PACE-signed AAX plug-ins, and PACE signing needs the iLok, which moves by hand between the Mac and
# this PC, so this runs here when you start it (the `sign-aax` command, or the Sign button in the prompt that
# bundle/install-aax-signer-windows.ps1 sets up). It is the PC's twin of bundle/sign-aax.sh.
#
#   sign-aax                    sign every release whose "AAX signing" run is waiting at "Sign on the PC"
#   sign-aax reversinator ...   sign these plug-ins' newest releases, waiting or not (for a test build,
#                               a "#test" line in plugins.txt, its newest pre-release counts too)
#   sign-aax -Force ...         re-sign even if the release already has a signed Windows AAX
#   sign-aax -Local ...         sign and verify only: no upload (leaves the zips in .\aax-signed)
#   sign-aax body-language      a plug-in built in another (private) repository: its plugins.txt line names
#                               that repository in a sixth field; the signed zip goes to its release there,
#                               and that repository's aax-installer.yml is started to rebuild the installer
#
# The bundle field of a plugins.txt line can name several bundles, separated by ";", for a release with more
# than one AAX plug-in (Mix Checker: Mix Checker Offline and Mix Checker Live). Each is signed and checked, and
# the one zip holds them all side by side. The product name given to PACE is the bundle's name, unless the
# entry says otherwise as "<bundle>=<product name>" (to keep the name a plug-in was first signed under).
#
# For each release it takes the unsigned AAX its build uploaded as an artifact ("<Name>-Windows-AAX-unsigned"),
# signs it, checks the signature and uploads "<Name>-<version>-Windows-AAX.zip" to the release. There's no
# notarisation on Windows, so the release's "AAX signing" run finishes as soon as the zip is there.
#
# Needs: gh (logged in), PACE's AAX code signing tools, the iLok, a code-signing certificate in
# Cert:\CurrentUser\My whose key is in a legacy CryptoAPI provider (wraptool can't use CNG keys), and
# %APPDATA%\SammyJ\pace.json:
#   { "account": "<iLok user ID>", "customerNumber": "<from PACE Central>",
#     "customerName": "<company name as PACE Central has it>", "signId": "<certificate SHA1 thumbprint>",
#     "wraptool": "C:\\Program Files\\PACEAntiPiracy\\Eden\\Fusion\\Versions\\6\\bin\\wraptool.exe" }
# The first signing asks wraptool for your iLok password once (run wraptool with --password yourself); it
# keeps it after that. Works in Windows PowerShell 5.1.

$ErrorActionPreference = 'Stop'
$repo = if ($env:GH_REPO) { $env:GH_REPO } else { 'samueljustice/plugins' }
$config = if ($env:SAMMYJ_PACE_CONFIG) { $env:SAMMYJ_PACE_CONFIG } else { Join-Path $env:APPDATA 'SammyJ\pace.json' }
$stage = 'Sign on the PC'
$here = $PSScriptRoot

$force = $false
$localOnly = $false
$wanted = @()
foreach ($arg in $args) {
  switch -Regex ([string]$arg) {
    '^--?force$' { $force = $true; continue }
    '^--?local$' { $localOnly = $true; continue }
    '^(-h|--?help|-\?)$' {
      Get-Content $PSCommandPath -TotalCount 22 | ForEach-Object { $_ -replace '^# ?', '' }
      exit 0
    }
    '^-' { Write-Host "Unknown option $arg"; exit 2 }
    default { $wanted += [string]$arg }
  }
}

# Runs a program and returns its exit code and output. Builds the command line itself, because Windows
# PowerShell 5.1 drops quotes inside arguments it passes to programs, and reads the output as UTF-8.
function Invoke-Tool {
  param([string]$Exe, [string[]]$ArgList, [int]$TimeoutMinutes = 15)
  $quoted = foreach ($a in $ArgList) {
    if ($a -ne '' -and $a -notmatch '[\s"]') { $a; continue }
    $s = '"'
    $slashes = 0
    foreach ($ch in $a.ToCharArray()) {
      if ($ch -eq '\') { $slashes++; continue }
      if ($ch -eq '"') { $s += ('\' * ($slashes * 2 + 1)) + '"' }
      else { $s += ('\' * $slashes) + $ch }
      $slashes = 0
    }
    $s + ('\' * ($slashes * 2)) + '"'
  }
  $psi = New-Object Diagnostics.ProcessStartInfo
  $psi.FileName = $Exe
  $psi.Arguments = $quoted -join ' '
  $psi.UseShellExecute = $false
  $psi.CreateNoWindow = $true
  $psi.RedirectStandardOutput = $true
  $psi.RedirectStandardError = $true
  $psi.StandardOutputEncoding = [Text.Encoding]::UTF8
  $psi.StandardErrorEncoding = [Text.Encoding]::UTF8
  $p = [Diagnostics.Process]::Start($psi)
  $out = $p.StandardOutput.ReadToEndAsync()
  $err = $p.StandardError.ReadToEndAsync()
  if (-not $p.WaitForExit($TimeoutMinutes * 60000)) {
    try { $p.Kill() } catch {}
    return [pscustomobject]@{ ExitCode = -1; Out = $out.Result; Err = "Timed out after $TimeoutMinutes minutes" }
  }
  $p.WaitForExit()
  [pscustomobject]@{ ExitCode = $p.ExitCode; Out = $out.Result; Err = $err.Result }
}

function Invoke-Gh {
  param([string[]]$ArgList, [switch]$AllowFailure)
  $r = Invoke-Tool -Exe 'gh' -ArgList $ArgList
  if ($r.ExitCode -ne 0 -and -not $AllowFailure) {
    throw "gh $($ArgList -join ' ') failed: $($r.Err.Trim())"
  }
  $r
}

function Get-Lines([string]$Text) { @($Text -split "`r?`n" | Where-Object { $_ -ne '' }) }

# The repository a plug-in is built in: the sixth field of its plugins.txt line, or empty for this one.
function Get-OwnRepo([string]$Line) {
  $f = $Line.Split('|')
  if ($f.Count -ge 6 -and $f[5].Trim()) { $f[5].Trim() } else { '' }
}

if (-not (Get-Command gh -ErrorAction SilentlyContinue)) { Write-Host 'gh (GitHub CLI) not found'; exit 1 }
if (-not (Test-Path $config)) { Write-Host "Missing $config (see the top of this script)"; exit 1 }
$pace = Get-Content $config -Raw | ConvertFrom-Json
foreach ($k in 'account', 'customerNumber', 'customerName', 'signId') {
  if (-not $pace.$k) { Write-Host "$config has no ""$k"""; exit 1 }
}
$wraptool = if ($pace.wraptool) { $pace.wraptool } else { 'C:\Program Files\PACEAntiPiracy\Eden\Fusion\Versions\6\bin\wraptool.exe' }
if (-not (Test-Path $wraptool)) { Write-Host "wraptool not found at $wraptool"; exit 1 }
# wraptool needs PACE_FUSION_HOME, which shells opened before PACE's installer ran don't have.
if (-not $env:PACE_FUSION_HOME) {
  $env:PACE_FUSION_HOME = [Environment]::GetEnvironmentVariable('PACE_FUSION_HOME', 'Machine')
  if (-not $env:PACE_FUSION_HOME) { $env:PACE_FUSION_HOME = (Split-Path (Split-Path $wraptool)) + '\' }
}
$cert = Get-Item "Cert:\CurrentUser\My\$($pace.signId)" -ErrorAction SilentlyContinue
if (-not $cert -or -not $cert.HasPrivateKey) {
  Write-Host "Signing certificate $($pace.signId) (with its private key) isn't in Cert:\CurrentUser\My"; exit 1
}

$work = Join-Path ([IO.Path]::GetTempPath()) ("sammyj-aax-" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $work | Out-Null
$out = Join-Path (Get-Location).Path 'aax-signed'
$plugins = @(Get-Content (Join-Path $here 'plugins.txt') | Where-Object { $_ -and -not $_.StartsWith('#') })
# Test builds ("#test " lines in plugins.txt) are signed like the others while their run waits.
$testBuilds = @(Get-Content (Join-Path $here 'plugins.txt') | Where-Object { $_.StartsWith('#test ') } | ForEach-Object { $_.Substring(6) })

try {
  # What to sign: id, tag and version of each release.
  $targets = @()
  if ($wanted.Count -gt 0) {
    # Each plug-in's newest published release whose tag is "<prefix>X.Y.Z" (as bundle/resolve-releases.sh).
    $tags = Get-Lines (Invoke-Gh @('release', 'list', '-R', $repo, '--limit', '200', '--exclude-drafts',
                                   '--exclude-pre-releases', '--json', 'tagName', '--jq', '.[].tagName')).Out
    $allTags = $null # with pre-releases, fetched only if a test build is named
    foreach ($id in $wanted) {
      $line = $plugins | Where-Object { $_.Split('|')[0] -eq $id } | Select-Object -First 1
      $candidates = $tags
      if (-not $line) {
        # A test build ("#test" line): its releases are pre-releases, so look at those too.
        $line = $testBuilds | Where-Object { $_.Split('|')[0] -eq $id } | Select-Object -First 1
        if ($line) {
          if ($null -eq $allTags) {
            $allTags = Get-Lines (Invoke-Gh @('release', 'list', '-R', $repo, '--limit', '200', '--exclude-drafts',
                                              '--json', 'tagName', '--jq', '.[].tagName')).Out
          }
          $candidates = $allTags
        }
      }
      if (-not $line) { Write-Host "Unknown plug-in or no release: $id"; exit 1 }
      $prefix = $line.Split('|')[1]
      $own = Get-OwnRepo $line
      if ($own) {
        # Built in its own repository: its releases there, pre-releases included.
        $candidates = Get-Lines (Invoke-Gh @('release', 'list', '-R', $own, '--limit', '200', '--exclude-drafts',
                                             '--json', 'tagName', '--jq', '.[].tagName')).Out
      }
      $tag = $candidates | Where-Object { $_ -match ('^' + [regex]::Escape($prefix) + '\d+\.\d+\.\d+$') } |
               Sort-Object { [version]$_.Substring($prefix.Length) } | Select-Object -Last 1
      if (-not $tag) { Write-Host "Unknown plug-in or no release: $id"; exit 1 }
      $targets += [pscustomobject]@{ Id = $id; Tag = $tag; Version = $tag.Substring($prefix.Length) }
    }
  } else {
    # Releases whose "AAX signing" run is waiting at this machine's stage. Run titles end with the tag.
    # GitHub's --status filter can miss a run that is plainly in progress (seen with doomeq-v0.0.2),
    # so list the latest runs and pick the in-progress ones here.
    $runs = Get-Lines (Invoke-Gh @('run', 'list', '-R', $repo, '--workflow', 'aax-signing.yml',
                                   '--limit', '50', '--json', 'databaseId,displayTitle,status', '--jq',
                                   '.[] | select(.status == "in_progress") | "\(.databaseId)|\(.displayTitle)"')).Out
    foreach ($r in $runs) {
      $run, $title = $r.Split('|', 2)
      $jobs = Get-Lines (Invoke-Gh @('run', 'view', $run, '-R', $repo, '--json', 'jobs', '--jq',
                                     '.jobs[] | "\(.name)|\(.status)"')).Out
      if ($jobs -notcontains "$stage|in_progress") { continue }
      $tag = $title.Split(' ')[-1]
      $cut = $tag.LastIndexOf('-v')
      if ($cut -lt 0) { continue }
      $targets += [pscustomobject]@{ Id = $tag.Substring(0, $cut); Tag = $tag; Version = $tag.Substring($cut + 2) }
    }
    if ($targets.Count -eq 0) {
      Write-Host 'Nothing is waiting for the PC. To sign a release anyway: sign-aax <plug-in>, e.g. sign-aax reversinator'
      exit 0
    }
  }

  $signed = @()
  $skipped = @()

  foreach ($t in $targets) {
    $line = $plugins | Where-Object { $_.Split('|')[0] -eq $t.Id } | Select-Object -First 1
    if (-not $line) { $line = $testBuilds | Where-Object { $_.Split('|')[0] -eq $t.Id } | Select-Object -First 1 }
    if (-not $line) { Write-Host "== $($t.Tag): not in bundle/plugins.txt"; $skipped += "$($t.Tag): unknown plug-in"; continue }
    $fields = $line.Split('|')
    $name = $fields[2]
    # "A;B=Product": the bundles, each with the product name PACE signs it under (its own name by default).
    $bundles = @($fields[3].Split(';') | ForEach-Object { $_.Trim() } | Where-Object { $_ } | ForEach-Object {
      $parts = $_.Split('=', 2)
      [pscustomobject]@{ Name = $parts[0].Trim(); Product = $(if ($parts.Count -gt 1 -and $parts[1].Trim()) { $parts[1].Trim() } else { $parts[0].Trim() }) }
    })
    $own = Get-OwnRepo $line
    $tRepo = if ($own) { $own } else { $repo }
    Write-Host "== $name $($t.Version) ($($t.Tag))$(if ($own) { " in $own" })"

    $assets = Get-Lines (Invoke-Gh @('release', 'view', $t.Tag, '-R', $tRepo, '--json', 'assets', '--jq', '.assets[].name')).Out
    if (-not $force -and -not $localOnly -and ($assets -match '-Windows-AAX\.zip$')) {
      Write-Host '   already has a signed Windows AAX (use -Force to redo it)'
      $skipped += "${name}: already signed"
      continue
    }

    # Filtered by conclusion here: GitHub returns nothing when --status is combined with --workflow and --branch
    # for a tag (seen with body-language-v0.2.5, whose tag run reused its pull request's builds).
    $run = (Invoke-Gh @('run', 'list', '-R', $tRepo, '--workflow', "build-release_$($t.Id).yml", '--branch', $t.Tag,
                        '--limit', '10', '--json', 'databaseId,conclusion',
                        '--jq', '[.[] | select(.conclusion == "success")][0].databaseId // empty')).Out.Trim()
    if (-not $run) {
      Write-Host "   no successful build of $($t.Tag) found"
      $skipped += "${name}: no build of $($t.Tag)"
      continue
    }
    $artifact = Get-Lines (Invoke-Gh @('api', "repos/$tRepo/actions/runs/$run/artifacts", '--jq',
                                       '.artifacts[] | select(.name | endswith("-Windows-AAX-unsigned")) | select(.expired | not) | .name')).Out |
                  Select-Object -First 1
    if (-not $artifact) {
      Write-Host "   the $($t.Tag) build has no (unexpired) Windows AAX artifact"
      $skipped += "${name}: no AAX artifact in $($t.Tag)'s build"
      continue
    }
    $short = $artifact.Substring(0, $artifact.Length - '-Windows-AAX-unsigned'.Length)

    $dir = Join-Path $work $t.Id
    New-Item -ItemType Directory -Force (Join-Path $dir 'dl') | Out-Null
    Invoke-Gh @('run', 'download', $run, '-R', $tRepo, '-n', $artifact, '-D', (Join-Path $dir 'dl')) | Out-Null
    $zip = Get-ChildItem (Join-Path $dir 'dl') -Filter *.zip | Select-Object -First 1
    if (-not $zip) { Write-Host "   $artifact has no zip in it"; exit 1 }
    Expand-Archive -Path $zip.FullName -DestinationPath $dir -Force
    foreach ($b in $bundles) {
      $bundle = $b.Name
      $plugin = Join-Path $dir "$bundle.aaxplugin"
      $binary = Join-Path $plugin "Contents\x64\$bundle.aaxplugin"
      if (-not (Test-Path $binary)) { Write-Host "   $bundle.aaxplugin\Contents\x64\$bundle.aaxplugin not in $artifact"; exit 1 }

      # Sign the outer folder; wraptool finds and signs Contents\x64\<bundle>.aaxplugin itself.
      Write-Host "   signing $bundle with PACE (account $($pace.account), product $($b.Product))"
      $r = Invoke-Tool -Exe $wraptool -ArgList @('sign', '--allowsigningservice', '--account', $pace.account,
             '--customernumber', $pace.customerNumber, '--customername', $pace.customerName,
             '--productname', $b.Product, '--signid', $pace.signId, '--in', $plugin)
      $log = ($r.Out + $r.Err).Trim()
      if ($r.ExitCode -ne 0) {
        Write-Host $log
        Write-Host '   wraptool failed. The iLok may not be in this PC: plug it in here, then run sign-aax again.'
        exit 1
      }

      # PACE's check (Windows only accepts the inner DLL), then that Windows sees our certificate's signature.
      # A self-signed certificate isn't trusted by Windows, so only the signer is checked, not the trust.
      $v = Invoke-Tool -Exe $wraptool -ArgList @('verify', '--in', $binary)
      $verify = ($v.Out + $v.Err).Trim()
      if ($verify -notmatch 'The binary was signed') { Write-Host $verify; Write-Host "   PACE signature of $bundle didn't verify"; exit 1 }
      $auth = Get-AuthenticodeSignature $binary
      if (-not $auth.SignerCertificate -or $auth.SignerCertificate.Thumbprint -ne $pace.signId) {
        Write-Host "   $bundle's DLL isn't Authenticode-signed with certificate $($pace.signId) ($($auth.StatusMessage))"; exit 1
      }
    }

    # tar.exe (not Compress-Archive) so hidden files such as desktop.ini are kept.
    $final = "$short-$($t.Version)-Windows-AAX.zip"
    $dest = if ($localOnly) { $out } else { $dir }
    New-Item -ItemType Directory -Force $dest | Out-Null
    $zipPath = Join-Path $dest $final
    if (Test-Path $zipPath) { Remove-Item $zipPath -Force }
    $inZip = @($bundles | ForEach-Object { "$($_.Name).aaxplugin" })
    $z = Invoke-Tool -Exe 'tar.exe' -ArgList (@('-a', '-c', '-f', $zipPath, '-C', $dir) + $inZip)
    if ($z.ExitCode -ne 0) { Write-Host $z.Err; Write-Host "   couldn't zip $($inZip -join ', ')"; exit 1 }

    if ($localOnly) {
      Write-Host "   signed: $zipPath (not uploaded)"
      $signed += "$name $($t.Version) (local only)"
      continue
    }
    Invoke-Gh @('release', 'upload', $t.Tag, '-R', $tRepo, $zipPath, '--clobber') | Out-Null
    Write-Host "   uploaded $final"
    if ($own) {
      # Its own repository rebuilds the Windows installer with the signed AAX.
      Invoke-Gh @('workflow', 'run', 'aax-installer.yml', '-R', $own, '-f', "tag=$($t.Tag)") | Out-Null
      Write-Host "   started $own's aax-installer.yml for $($t.Tag)"
    }
    $signed += "$name $($t.Version)"
  }

  Write-Host ''
  foreach ($s in $signed) { Write-Host "Signed:  $s" }
  foreach ($s in $skipped) { Write-Host "Skipped: $s" }
  if (-not $localOnly -and $signed.Count -gt 0) {
    Write-Host "Published; each release's AAX signing run finishes once it sees the Windows AAX."
  }
  exit 0
} finally {
  Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
}
