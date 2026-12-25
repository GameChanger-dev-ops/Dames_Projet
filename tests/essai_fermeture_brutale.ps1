# Essai de fermeture brutale : tests.exe joue et sauvegarde sans s'arreter, on
# le tue (comme "Fin de tache"), puis on verifie qu'une partie valide se relit
# et que chaque lancement reprend bien apres le precedent.
#
#   powershell -ExecutionPolicy Bypass -File tests\essai_fermeture_brutale.ps1
#
# A lancer apres un build (tests\lancer_tests.ps1).
param([int]$Fois = 30)
$ErrorActionPreference = "Stop"
$racine = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $racine "Build\Bin\Debug-Windows\tests\tests.exe"
$dossier = Join-Path $env:TEMP ("dames_essai_brutal_" + $PID)
New-Item -ItemType Directory -Path $dossier | Out-Null

$precedente = 0; $abimees = 0; $pireAge = 0.0; $echec = $false
try {
    for ($i = 1; $i -le $Fois; $i++) {
        $jeu = Start-Process $exe -ArgumentList "--ecrire", "`"$dossier`"" -PassThru -WindowStyle Hidden
        Start-Sleep -Milliseconds (Get-Random -Minimum 300 -Maximum 900)
        if ($jeu.HasExited) { Write-Host "ECHEC : le jeu s'est arrete seul." -ForegroundColor Red; $echec = $true; break }
        $mort = Get-Date
        $jeu.Kill(); $jeu.WaitForExit()

        # Etat de partie_0.sav ; de partie_1.sav ; resultat retenu ; numero de sauvegarde
        $lu = (& $exe --relire $dossier).Trim().Split(";")
        if ($lu[0] -ne "ok" -or $lu[1] -ne "ok") { $abimees++ }
        if ($lu[2] -ne "ok" -or [int]$lu[3] -le $precedente) {
            Write-Host "ECHEC a la fermeture $i : $($lu -join ' ; ')" -ForegroundColor Red
            $echec = $true; break
        }
        $precedente = [int]$lu[3]
        $derniere = (Get-ChildItem $dossier | Sort-Object LastWriteTime | Select-Object -Last 1).LastWriteTime
        $pireAge = [Math]::Max($pireAge, ($mort - $derniere).TotalMilliseconds)
    }
} finally {
    if ($jeu -and -not $jeu.HasExited) { $jeu.Kill() }
    Remove-Item -Recurse -Force $dossier
}
if ($echec) { exit 1 }
Write-Host ("OK : {0} fermetures brutales, {0} parties reprises. {1} fois un des deux fichiers etait abime et l'autre a servi. {2} sauvegardes ecrites au total, la derniere avait au pire {3:N0} ms." -f $Fois, $abimees, $precedente, $pireAge) -ForegroundColor Green
