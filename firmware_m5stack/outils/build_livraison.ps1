# Compile le firmware A LIVRER : console de banc absente (elle contourne la securite).
# A lancer depuis le terminal ESP-IDF, dans firmware_m5stack :  .\outils\build_livraison.ps1
# Retour au firmware de banc (console active) :  idf.py -DRECYSTATION_LIVRAISON=0 build
idf.py -DRECYSTATION_LIVRAISON=1 build 2>&1 | Tee-Object -FilePath build_livraison.log
if ($LASTEXITCODE -ne 0) { Write-Host "ECHEC de la compilation : voir build_livraison.log"; exit 1 }
Write-Host "Firmware de livraison compile : build\recystation_stamplc.bin"
Write-Host "Verifier au demarrage : AUCUN avertissement 'CONSOLE DE BANC ACTIVE' ne doit apparaitre."
