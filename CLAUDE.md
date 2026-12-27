# texturr

Plugin VST3 (Windows + macOS), JUCE 8 + CMake 3.22+.
Modulos: granular tipo Portal, modulacion ritmica tipo Infiltrator, filtro/saturacion.

## Fases (esperar confirmacion al final de cada una)
1. Motor granular minimo: Size, Density, Pitch, Mix, LP, tanh.
1.5. Completar Modulo A: spray, offset, sync, escala, reverse, spread, shape, voices,
     feedback con HP/LP.
2. Secuenciador de 16 pasos sincronizado, 2 LFO, seguidor de envolvente, matriz de modulacion.
3. UI en tonos cafe, sin sombras, disco XY, buen contraste en textos y bordes.
4. 2-3 slots de efectos (Delay / Reverb / Bitcrush).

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
- Fase 1.5 antes que la 2 (primero el sonido).
- La escala cuantiza el intervalo desde la nota original; no detecta tonalidad.
- Feedback: salida del motor -> HP -> LP -> tanh -> buffer, maximo 0.95.
- Sync alinea los granos a la rejilla del host mientras reproduce.
- Referencia de funciones: autochroma. Interfaz, presets y codigo propios; no copiar su diseno.
- Tres capas independientes (buffer, filtro y nivel propios).
- Interfaz beige claro por defecto, con skins editables (sustituye el cafe, que queda como skin).
- Perillas grises; arco verde pastel en capas, amarillo en efectos y salida, rojo en modulacion.
- Captura y prueba de presets: cmake -DTEXTURR_SNAPSHOT=ON, ejecutar texturr_snapshot salida.png.
- Delay y reverb propios, despues de las capas (delay -> reverb).
- Pantalla: onda grande con los granos; controles por paginas.
- Cadena: capas -> drive -> Mix (potencia constante) -> pasos -> chorus -> delay -> reverb -> salida.
- Modos por capa: Cloud, Loop, Glitch. Secuenciador de 16 pasos, un efecto por paso.
- Chorus estilo Juno-60: I 0.513 Hz, II 0.863 Hz, I+II 9.75 Hz (cifras de mediciones publicadas).
- Demo de audio sin DAW: texturr_snapshot --demo salida.wav
- Autor y fabricante: AsthomHB. Entrega: .pkg (Mac) y .exe (Windows) en un borrador de Release.
- El foco del plugin es crear texturas: modo Texture (acorde + frase de 8 pasos + difusion), entre "texturas" y "frases".
