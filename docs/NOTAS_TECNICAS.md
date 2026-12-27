# STRINX 1.0 - notas tecnicas y validacion

## Lo que traian las grabaciones
3 archivos (violin 44.1 kHz, viola y chelo 48 kHz), cada uno con 4 notas de ~2 s separadas por silencio digital, una por cuerda al aire:
violin G3-D4-A4-E5, viola C3-G3-D4-A4, chelo C2-G2-D3-A3, afinadas a A=440 (medido con YIN). Arco lento: la subida natural dura 0.4-1.2 s y el sostenido
trae un vibrato natural leve. Con solo 4 muestras por instrumento, la calidad depende de tres cosas, que se midieron:

## 1) Bucles de sostenido (tools/build_assets.py)
El nivel de cada nota se aplana, y se busca el par (inicio, fin) de bucle que (a) continua en FASE (correlacion de las ventanas que se mezclan y de las siguientes),
(b) tiene el mismo nivel en ambas ventanas y (c) es lo mas largo posible. Resultado: bucles de 0.9-1.5 s (antes 0.3-0.6 s con un criterio mas simple).
El cruce del bucle es de **potencia constante ajustada a la correlacion medida de cada nota**.
Prueba (renders de 14 s): el hundimiento de nivel en los cruces es igual al de puntos al azar fuera de ellos (0.1-1.2 dB frente a 0.2-2.2 dB de control);
sin clics (derivada en el cruce 1.0-1.3 veces el percentil 99). Sostenidos de 12 s: variacion natural de 0.6-3.6 dB, sin NaN.

## 2) Transposicion
Interpolador sinc Kaiser de 16 cruces por cero, con filtro anti-aliasing automatico al subir de tono (la ventana se ensancha con la razon de lectura).
Afinacion en todo el rango, con la desafinacion aleatoria de +-2.5 cents que se anade a proposito para que dos notas iguales no se anulen:
error medio 2.4-3.7 cents, peor caso 10.4 cents (medido con YIN en cada nota MIDI del rango, los tres instrumentos).

## 3) Timbre al transponer (decision basada en datos)
- **Descartado**: filtro que corrige las resonancias del cuerpo del instrumento (estimadas con las 4 cuerdas). Probado prediciendo una cuerda retenida: mejoraba
  en 9 de 18 casos y empeoraba en los otros 9 (error medio 4.71 -> 4.49 dB). Un filtro que a veces empeora el timbre no entra en un plugin de calidad.
- **Adoptado**: mezcla de las dos cuerdas vecinas (la inferior subida + la superior bajada, con potencia constante y peso suavizado). En una cuerda al aire suena solo esa muestra.
  Probado con cuerdas retenidas: error medio 2.92 dB frente a 3.08 dB de la mejor cuerda individual y 6.34 dB de la peor (en una prueba, la cuerda equivocada daba 12 dB).
  Como no se sabe de antemano cual vecina es la buena, la mezcla evita el peor caso. Se puede desactivar en AVANZADO.

## 4) Recursos
16 voces + cadena de efectos completa (chorus, lofi, delay, reverb): ~9.4% de un nucleo a 48 kHz. Muestras: ~8 MB para los tres instrumentos (se cargan al abrir el plugin).
Las muestras viajan dentro del .vst3 (FLAC 16 bit estereo, ~2 MB en total) junto con las fotos (PNG, ~0.7 MB).

## 5) Efectos
Chorus (2 voces por canal, LFO en cuadratura), delay estereo con repeticiones que se oscurecen, reverb FDN de 8 lineas (matriz Householder, modulada, RT60 0.35-5.9 s),
lo-fi (wow/flutter + apagado de agudos + siseo/crujido; saturacion + reduccion de bits; simulacion de altavoz), volumen/pan y limitador suave.
Pruebas: reverb con cola decreciente, delay con feedback maximo durante 20 s sin crecer ni NaN.

## 6) Limites conocidos
- Las notas por encima de la cuerda mas aguda (violin >E5, viola >A4, chelo >A3) son transposiciones de una sola cuerda; suenan mas delgadas.
- No hay pizzicato: no hay grabacion real de pizzicato y sintetizarlo no daria calidad.
- Las muestras vienen de una grabacion con arco lento; "Marcato", "Staccato" y "Tremolo" se derivan del sostenido grabado con envolvente y modulacion, sin ataque de arco real.
- Sin compilar en JUCE en este entorno: el nucleo (Core, Fx) se compilo y probo con g++ -Wall -Wextra sin avisos; la interfaz y el procesador se revisaron linea a linea.
