# AfinaVox

## Compilar
1. Instala CMake, Git y Visual Studio 2022 (con "Desarrollo para escritorio con C++") en Windows, o Xcode en Mac.
2. En esta carpeta:
       cmake -B build
       cmake --build build --config Release
3. Copia `AfinaVox.vst3` (en `build/AfinaVox_artefacts/.../VST3`) a:
   - Windows: C:\Program Files\Common Files\VST3
   - Mac: ~/Library/Audio/Plug-Ins/VST3

## Uso
Para voz sola (una nota a la vez). Efecto robótico: Velocidad 0. Natural: 40 a 80 ms.
