# texturr

Plugin VST3 (Windows + macOS), JUCE 8 + CMake 3.22+.
Modulos: granular tipo Portal, modulacion ritmica tipo Infiltrator, filtro/saturacion.

## Fases (esperar confirmacion al final de cada una)
1. Motor granular minimo: Size, Density, Pitch, Mix, LP, tanh.
2. Secuenciador de 16 pasos sincronizado, 2 LFO, seguidor de envolvente, matriz de modulacion.
3. UI pastel: fondo #f4f1ec, lavanda #c4bae3, salvia #9fc2c7, acento #e1ca46,
   sin sombras, XY circular, buen contraste en textos y bordes.
4. (Opcional) 2-3 slots de efectos (Delay / Reverb / Bitcrush).

## Reglas
- Hilo de audio: sin asignaciones, locks ni E/S.
- Todo parametro automatizable usa SmoothedValue.
- Estado de filtros propio; no depender de internos de JUCE.
- No inventar APIs de JUCE.
- Decisiones DSP: 2 opciones + recomendacion, y esperar respuesta antes de programar.
- En cada entrega: archivos cambiados, por que y trampas conocidas.
- Los repos de referencia son solo para ideas: no copiar codigo.

## Decisiones tomadas
- Disparo de granos a intervalo regular.
- Pitch alto: se empieza a leer mas atras (no se acorta el grano).
- Ganancia por solapamiento: 1/sqrt(N).
