# STRINX 1.0 - cuerdas con grabaciones reales (VST3, TapeLab)

Violin, viola y chelo grabados de verdad (las 4 cuerdas al aire de cada instrumento, afinacion estandar). El plugin los toca en todo el rango con
bucles de sostenido sin saltos, mezcla inteligente entre cuerdas vecinas y articulaciones. Pensado para consumir poca RAM (~8 MB de muestras los tres).

## Como compilarlo (GitHub Actions)
1. Sube TODO el contenido de esta carpeta a un repositorio (incluida `.github/workflows/build.yml` y la carpeta `Assets`).
2. Pestana **Actions** -> flujo **STRINX** -> descarga el artefacto **STRINX**.
3. Copia `STRINX.vst3` a `C:\Program Files\Common Files\VST3` y en FL Studio: Options > Manage plugins > Find installed plugins.

## Diseno
Copia el diseno de la referencia: titulo e instrumento a la izquierda, selector de articulacion con flechas, barras ADSR (a d s r), volumen/pan, la foto del
instrumento al centro (flechas a los lados para cambiar entre violin, viola y chelo), cuatro grupos de perillas a la derecha (REVERB size/wdth/mix, CHORUS freq/mod/mix,
DELAY time/fdbk/mix, LOFI wear/dirt/cab) y teclado abajo (se ajusta al rango del instrumento).
- **Tema oscuro / claro**: menu (las tres rayas, abajo a la izquierda) > Tema claro.
- **Tamano 50% - 400%**: clic en el titulo "STRINX" (se recuerda).
- **Pantalla de inicio**: la primera vez pide nombre e idioma (English / Espanol); se pueden cambiar desde el menu.
- **AVANZADO** (pestana arriba al centro): aloja de forma nativa tus efectos TapeLab (xQUILER, TAPERMATE, FRAGATIME, XPACEVERB) sin consumir nada hasta que pulsas CARGAR;
  ademas: velocidad / profundidad / retardo del vibrato, afinacion fina, sensibilidad a la velocity y la mezcla inteligente entre cuerdas.
- **Novedades**: tras actualizar a una version nueva sale una ventana con lo nuevo, una sola vez (tambien en el menu > Novedades).
- Nota sobre fotos: se asumio 1000694560 = viola, 1000694561 = violin, 1000694562 = chelo. Si alguna esta cambiada, edita `tools/build_photos.py` (MAP) y vuelve a generar `Assets/*.png`.

## Sonido y control
- Articulaciones: Sustain (Looped), Sustain Vibrato (Looped), Legato (Natural Bow, empieza en el inicio real del arco), Marcato, Staccato, Tremolo. Cada una fija un punto de partida de ADSR que puedes retocar.
- MIDI: velocity (fuerza + brillo), rueda de modulacion (vibrato + brillo), CC11 expresion, CC64 pedal, pitch bend +-2 semitonos. 16 voces.
- Rango: violin 55-96, viola 48-84, chelo 36-79 (numeros MIDI). Fuera de ese rango no suena.
- Las notas altas de cada instrumento (por encima de su cuerda mas aguda) son transposiciones: suenan mas delgadas que las de las cuerdas grabadas.

## Estructura
`Source/` motor (`Core.*`), efectos (`Fx.h`), plugin (`PluginProcessor.*`, `PluginEditor.*`), pantallas (`Overlays.*`), perfil, textos EN/ES, `FxRack.*` (anfitrion de efectos).
`Assets/` grabaciones preparadas (FLAC) y fotos (PNG). `tools/` scripts para regenerar los activos y pruebas del motor. Detalles: docs/NOTAS_TECNICAS.md.
