# LECC - Ensanchador Mono a Estéreo (VST3)

Compilar: sube el contenido de esta carpeta a un repositorio nuevo de GitHub y descarga el VST3 en Actions.
También: abre `LECC.jucer` en Projucer (JUCE 8), o usa
`cmake -B build -A x64` y `cmake --build build --config Release`.

Instalar: copia `LECC.vst3` a `C:\Program Files\Common Files\VST3` y busca plugins en FL Studio.

## Notas
- Mono: el centro se conserva; el efecto casi desaparece. Queda un resto muy bajo,
  que puede variar el nivel en menos de 1 dB. Ajuste: `monoTrace` en `Source/Widener.h` (0 = centro idéntico).
- Graves bajo 120 Hz: el efecto se filtra (24 dB/oct, antes y después).
- Fase: el Side se limita para que no supere al Mid (correlación sobre 0).
- Sin latencia. Prueba sin JUCE: `g++ -std=c++17 Tests/test.cpp -o test && ./test`
