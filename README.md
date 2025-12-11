# raytracer

Ein einfacher Raytracer in C++ im Rahmen des Moduls "Computergrafik" an der Hochschule Karlsruhe

## Inhalt

Dieses Projekt implementiert die Grundlagen eines Raytracers: ein Programm, das auf Basis simpler Geometrie, Licht und Kamera ein Bild rendert (hier: im .ppm-Format).

Wofür?
  - Zum Lernen der mathematischen und programmiertechnischen Grundlagen von Raytracing.  
  - Als einfache, verständliche Basis für Erweiterungen z.B. komplexere Materialien, Schatten, Reflexion, (TODO: Anti-Aliasing)  usw.
  - Als kleines Beispiel ohne große externe Abhängigkeiten.  

## Build & Run
Für einen sicheren Build:
  - Nutze MSYS2 MinGW64 (https://www.msys2.org/)

## Eingabe im MSYS2 Terminal
**Generiere Makefile**
  - "cmake -G "MinGW Makefiles" ."
**Baue Projekt nach Regeln der Makefile**
  - "mingw32-make"
  - oder: "mingw32-make clean" -> Zum löschen und rebuilden von temporären Files

# Resultat
Beispielausgabe (Cornell Box):

![Cornell Box](cornell_box.png)

