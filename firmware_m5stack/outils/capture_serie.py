#!/usr/bin/env python3
"""Capture la sortie serie du StamPLC dans un fichier (sans terminal interactif), pour que Claude la lise.

Usage (dans le PowerShell ESP-IDF, depuis firmware_m5stack) :
    python outils\\capture_serie.py COM12 30 monitor.log
        COM12 : port du StamPLC ; 30 : duree en secondes (defaut 30) ; monitor.log : fichier (defaut monitor.log)
Option --sans-reset : ne redemarre pas la carte a l'ouverture du port (sinon le script la redemarre, pour voir le demarrage complet).
Les codes de couleur ANSI sont retires ; chaque ligne est precedee de l'heure relative en secondes.
"""
import re, sys, time
try:
    import serial
except ImportError:
    sys.exit("pyserial manquant : lancer ce script depuis le PowerShell ESP-IDF (pyserial y est installe)")

args = [a for a in sys.argv[1:] if not a.startswith("--")]
reset = "--sans-reset" not in sys.argv
port = args[0] if args else "COM12"
duree = float(args[1]) if len(args) > 1 else 30.0
sortie = args[2] if len(args) > 2 else "monitor.log"
ansi = re.compile(rb"\x1b\[[0-9;]*[A-Za-z]")

s = serial.Serial(port, 115200, timeout=0.2)
if reset:                                   # impulsion de reset par RTS (EN), comme idf.py monitor
    s.dtr = False; s.rts = True; time.sleep(0.1); s.rts = False; time.sleep(0.05)
debut = time.time(); tampon = b""
with open(sortie, "w", encoding="utf-8") as f:
    f.write(f"# capture {port} {time.strftime('%Y-%m-%d %H:%M:%S')} pendant {duree:.0f} s (reset={reset})\n")
    while time.time() - debut < duree:
        tampon += s.read(4096)
        while b"\n" in tampon:
            ligne, tampon = tampon.split(b"\n", 1)
            texte = ansi.sub(b"", ligne).decode("utf-8", "replace").rstrip("\r")
            f.write(f"[{time.time() - debut:7.2f}] {texte}\n"); f.flush()
s.close()
print(f"{sortie} ecrit ({duree:.0f} s)")
