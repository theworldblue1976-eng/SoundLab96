# Contra A y C · Sound Lab 96

Selección del propietario, 17/12/2026. A es la referencia favorita. C se conserva como punto de partida y todavía requiere ajuste para bumping. Ambos son bajos de uso libre entre estilos. Conservar estos identificadores y crear otro para futuras variaciones.

| Referencia Lab96_Contra_ABCD.mp3 | ID | Nombre | Ganancia |
|---|---|---|---|
| 0 s | ENC96-SUB-A | Pure Pulse | 0,95 |
| 16 s | ENC96-SUB-C | Hollow PM | 0,831 |

Para selección explícita en render_midi.py usar {"parts":{"bass":"ENC96-SUB-A"}} o {"parts":{"bass":"ENC96-SUB-C"}}. No necesitan samples. No se modifica la elección automática predeterminada. El estado de la adaptación nativa queda pendiente de escucha.

En ambos, seno reiniciado, sin barrido de tono, ataque de 1 ms y constante exponencial de amplitud de 64 ms. Core interpreta el decay como cinco constantes, de ahí 0,320 s. En C, PM de 2 radianes a velocidad 127 y razón 2 a 1. VoiceExtension interpreta 0,105 s como cinco constantes de 21 ms. Separar las notas para reiniciar fase. La velocidad también afecta a la intensidad de PM.

Prueba local con Renderer/main.cpp compilado en C++17 y banco de make_bank. Notas 40, 40, 28, 33, 36 y 38, velocidad 127, gate 168 ms, separación de ataques de 300 ms. Estéreo idéntico, sin recortes en los seis renders a 44,1/48/96 kHz. A 48 kHz el RMS de los 180 ms iniciales fue 0,09989 para A y 0,09999 para C frente a 0,1 en los originales. Correlación lineal sin desplazar 0,9887 y 0,9902. El filtro, el rechazo de continua y la envolvente final cambian ligeramente la onda. No equivale a aprobación perceptiva ni a una prueba en Live.

La comparación SoundLab96_PurePulse_HollowPM.mp3 alterna original y render nativo de cada bajo cada cuatro segundos con el mismo bombo sintético de referencia a 148 BPM.
