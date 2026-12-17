# SoundLab96 · Vídeo 01 · 16 recetas de síntesis

[Recipes.json](Recipes.json) contiene candidatos independientes con los 18 parámetros de voz y los 22 de VoiceExtension en el orden de ENC96. Son diseños propios para audición. V identifica una [ventana de subtítulos en Master Lab](https://github.com/theworldblue1976-eng/master-lab-96/blob/research/books-01-20261217/Knowledge/Research/Video01/Fichas.md). No se importaron presets, MIDI, muestras ni racks de los vídeos.

## Escucha por número

SoundLab96_Video01_16.mp3 usa cinco segundos por sonido. El ID completo se forma añadiendo las dos cifras a ENC96-VID-. Picos absolutos de muestra antes de nivelar la escucha, en unidades lineales y en el orden indicado.

| Inicio | ID y nombre | Rol | Fuentes | 44,1 / 96 / 48 kHz |
|---|---|---|---|---|
| 0:00 | 01 · Rolling Ink | bass | V038, V066 | 0.0756 / 0.0756 / 0.0756 |
| 0:05 | 02 · Knock 16 | bass | V040, V064 | 0.1136 / 0.1136 / 0.1136 |
| 0:10 | 03 · Dry Current | bass | V140, V154 | 0.1121 / 0.112 / 0.1121 |
| 0:15 | 04 · Dub Window | chords | V060 | 0.1095 / 0.1101 / 0.1105 |
| 0:20 | 05 · Low Glass | chords | V144, V088 | 0.1172 / 0.1172 / 0.1172 |
| 0:25 | 06 · Needle Stab | details | V064, V128 | 0.1229 / 0.1194 / 0.1223 |
| 0:30 | 07 · Short Brass | lead | V182, V164 | 0.0919 / 0.0924 / 0.0922 |
| 0:35 | 08 · Signal Horn | lead | V054, V070 | 0.1375 / 0.1378 / 0.1375 |
| 0:40 | 09 · Fifth Wire | lead | V134 | 0.095 / 0.0939 / 0.0942 |
| 0:45 | 10 · Night Pluck | arpeggio | V104, V136 | 0.1061 / 0.106 / 0.1066 |
| 0:50 | 11 · Pulse Key | arpeggio | V006, V114 | 0.1121 / 0.1122 / 0.1121 |
| 0:55 | 12 · Acid Reply | acid | V154, V162 | 0.1664 / 0.1664 / 0.1659 |
| 1:00 | 13 · Slow Canopy | pad | V110, V092 | 0.0973 / 0.1025 / 0.1044 |
| 1:05 | 14 · Fifth Mist | pad | V138 | 0.1391 / 0.1461 / 0.1471 |
| 1:10 | 15 · Dust Tom | details | V002, V034 | 0.0928 / 0.0916 / 0.0926 |
| 1:15 | 16 · Arc Attack | details | V130, V166 | 0.1101 / 0.11 / 0.11 |

## Cómo variarlos sin perder su función

Todos los valores del banco son propuestas de adaptación. La excepción de procedencia numérica son las referencias de +36 semitonos y caída de 16 o unos 15 ms de V040 y V064. El tiempo de VoiceExtension corresponde a cinco constantes exponenciales. Al final de pd queda aproximadamente el 0,67 % del desplazamiento inicial. La curvatura del instrumento mostrado puede diferir. El motor usa wave 0 sierra, 1 pulso, 2 seno y 3 triangular. El modo 0 aquí es paso bajo. El campo env modifica el corte en octavas con dependencia de velocidad y seguimiento de nota. Los tiempos se expresan en segundos, excepto el sustain que es nivel.

| Receta | Control prioritario y prueba de descarte |
|---|---|
| 01 | Sierra, sub y caída del filtro de 109 ms. Si el primer golpe tras el bombo desaparece, comparar primero la cola del bombo y después el decay. |
| 02 | Pulso más seno con transitorio de tono. Comparar pitch 0 y 36 antes de subir drive. Es un stab independiente de Pure Pulse y Hollow PM. |
| 03 | Pulso con PWM lenta y sub. Comparar pwm 0 y 0,09. Si fluctúa el peso del ancla, preferir la variante estática. |
| 04 | Dos sierras ligeramente separadas y apertura breve. Evaluar primero seco. Permitir eco únicamente si deja espacio al siguiente acorde. |
| 05 | Triangular con seno a octava y PM tenue. Retirar PM antes de retocar la octava si molesta el ataque. |
| 06 | Barrido rápido con drive sobre sierra. Si compite con el hat, reducir profundidad de filtro o retirar el golpe. |
| 07 | El filtro tarda 22 ms en abrir y la amplitud 12 ms. Comparar la respuesta corta con el final del lead. |
| 08 | Pulso en tres voces, apoyo inferior y vibrato retardado. Revisar la octava inferior si invade al bajo. |
| 09 | Quinta y ruido. Quitar la quinta si altera la lectura armónica. Conservar como color de lead contextual. |
| 10 | Dos voces por nota, frase monofónica. Probar huecos de semicorchea y escuchar la cola al cambiar de nota. |
| 11 | Pulso móvil y capa a octava. Comparar amplitud y filtro con caídas cercanas antes de variar ritmo. |
| 12 | Pulso resonante corto para respuestas. No emula un circuito 303 ni añade automáticamente acento o slide. |
| 13 | La apertura del filtro llega después del ataque de amplitud. Acortar release si invade el regreso del kick. |
| 14 | Triangular con quinta suave para pedal. Omitirla si el acorde ya contiene tensión incompatible. |
| 15 | Tom tonal de seno, ruido y barrido. Es una voz de detalle tocable. No se clasifica como conga ni sustituye muestras de R04. |
| 16 | Golpe de seno con PM transitoria como aproximación al ataque FM. Comparar con pm 0. No sustituir el bombo principal sin prueba de fase. |

## Validación reproducible

Se compiló Renderer/main.cpp en C++17 y se añadió cada receta al diccionario de catalog(True) sólo en memoria en un ensayo local. Se seleccionó cada ID explícitamente por rol con make_bank. Se envió note-on con velocidad 112 y note-off en el canal de ese rol. El catálogo publicado no carga automáticamente esta carpeta. No se modificaron DSP, selector, políticas ni archivos de fábrica.

Dos bloques de dos segundos a 120 BPM. Bajos en MIDI 36 y 39 por bloque, con tres golpes tras cada negra para 01 y contras para 02 y 03. Acordes 55/60/63 y 55/60/65. Pads 48/55/63 y 48/55/65. Para las demás voces, ataques en 0, 0,25, 0,75, 1 y 1,25 segundos sobre MIDI 60, o 36 para 15 y 16. Intervalos 0, 7, 3, 0 y 5, con final en 3 en la segunda vuelta. Material de prueba propio, fuera del corpus.

Las 48 salidas tuvieron señal y máximo de muestra inferior a 0,999. Para el MP3 se usó la pasada de 48 kHz con ajuste de ganancia por fragmento hasta RMS 0,085 o pico 0,65, lo primero que se alcanzara. Fundido de seguridad de 10 ms al final de cada bloque de cinco segundos. MP3 estéreo 320 kb/s, 80 s decodificados y pico de muestra 0,6501. No se midió true peak ni se certifican ausencia de aliasing, parecido al tutorial, integración VST3 o preferencia de escucha.
