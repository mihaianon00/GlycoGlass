# SPDX-License-Identifier: GPL-3.0-only
# Măsoară memoria privată și procesorul pentru programele noastre, deja pornite. Exemplu: pwsh tools/soak.ps1 -Minutes 10
param([double]$Minutes = 1, [int]$Every = 10, [string]$Folder = (Split-Path $PSScriptRoot))
$own = { Get-Process app, guard -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$Folder*" } }
$first = @{}; & $own | ForEach-Object { $first[$_.Id] = @{ name = $_.Name; cpu = $_.TotalProcessorTime.TotalSeconds; mb = @() } }
if (-not $first.Count) { 'Programele nu sunt pornite.'; exit 1 }
$t = Get-Date; while (((Get-Date) - $t).TotalMinutes -lt $Minutes) { Start-Sleep $Every; & $own | ForEach-Object { if ($first[$_.Id]) { $first[$_.Id].mb += $_.PrivateMemorySize64 / 1MB; $first[$_.Id].end = $_.TotalProcessorTime.TotalSeconds } } }
$sec = ((Get-Date) - $t).TotalSeconds; $n = [Environment]::ProcessorCount
$first.Values | Sort-Object { $_.name } | ForEach-Object { $m = $_.mb | Measure-Object -Average -Maximum; '{0,-6} memorie medie {1:N1} MB, maxim {2:N1} MB, procesor {3:N3}% din tot laptopul ({4:N2}% dintr-un nucleu), {5:N0} s' -f $_.name, $m.Average, $m.Maximum, (($_.end - $_.cpu) / $sec / $n * 100), (($_.end - $_.cpu) / $sec * 100), $sec }
