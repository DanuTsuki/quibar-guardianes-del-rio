# 06 · Estado y pendientes

Fuente del plan completo: `PLAN_DE_ACCION.md` (fases 0–6 y bitácora). Aquí se resume **qué está hecho** y **qué falta**.
Última actualización: 21-10-2026.

## Hecho y verificado en PIE

- Perfil de render kiosco, iluminación, cielo propio y materiales (`04`).
- Avance automático por spline central, 3 carriles con splines editables, salto, entrada de teclado/mando/toque (`02`).
- Cámara estilo Temple Run (pitch -30°, brazo 850) (`02`).
- Animación de correr funcionando (aceleración ficticia para el `ABP_Unarmed`) (`02`).
- 111 gotas recolectables con flotación/rotación, contador `Elementos` en el Game Instance (`03`).
- HUD limpio con icono de gota + número (`03`).

## No verificado todavía

- Carriles y salto con **teclado/pantalla táctil reales** (solo se probó forzando variables).
- Sensación de cambio de carril y de la cámara en Juego independiente.
- El puente: el centro del spline allí es una interpolación recta (las tablas no son colisionables).
- Rendimiento en el **PC real del kiosco**.

## Pendiente (en orden sugerido)

1. **Obstáculos** (`Obstaculo_tronco`, `Salto_tronco`, rocas): colisión con "tropiezo" breve, sin castigo (Fase 2).
2. **Meta y zona de la Pocha**: trigger en el mirador, acción "Liberar", fin del recorrido (hoy el personaje sigue corriendo al final del spline).
3. **Máquina de estados** de un solo botón: Inicio (attract) → Carrera → Pocha → Resultados → Reinicio; temporizador de inactividad.
4. **Entrada de un solo botón** para el kiosco: definir gesto/botón para cambiar de carril (o simplificar a salto + auto-carril) con el cliente.
5. ✅ **JSON** de datos curiosos (08-12-2026): `Contenidos/contenidos_educativos.json` + `Contenidos/imagenes/`, plan B = banco interno, `Contenidos/LEEME.txt` para el personal. Falta: llevar al JSON los demás textos (misión, fin de nivel) si el cliente lo pide.
6. **Pantallas UMG**: inicio, ficha de la Pocha, resultados (mostrar `Elementos`), todo con tamaños grandes.
7. **Tipografía Montserrat Bold/ExtraBold**: importar el `.ttf` (idealmente el corporativo) y asignarlo en `WBP_HUD` y demás UI.
8. ✅ **Audio** (10-12-2026): música, ambientes y efectos en los tres niveles, el menú, la pantalla del nombre y el selector (`UQuibarAudioSubsystem` + `DA_BancoSonidos`, ver bitácora). Falta: sonido 3D para válvulas y mazas del nivel 2, y medir la mezcla en el PC del kiosco.
9. **Modelo de Quíbar**: cambiar `CharacterMesh0` + AnimBP en `BP_QuibarRunner` cuando diseño lo entregue.
10. **Robustez kiosco** y empaquetado Shipping (Fase 6); medición con `stat fps/unit/gpu` en el hardware real.
11. Limpieza: borrar `AutoCorrer`, variables `Izq/Der`, contadores `Hojas/Gotas/Semillas`, `Coleccionable_dorado` y el redirector `BP_Coleccionable` cuando se confirme que ya nada los usa.

## Decisiones abiertas (Fase 0)

Resolución/orientación del tótem, hardware de pruebas, quién edita el JSON y cómo, idiomas (ES/EN), disponibilidad del modelo 3D,
si el recorrido combinará hojas y semillas además de gotas.

## Historial de decisiones relevantes

- Movimiento por spline y carriles en vez de ejes (los ejes se desalineaban en curvas).
- Spline elevado 150 cm solo para editarlo cómodo; el jugador usa X/Y.
- Se descartaron monedas doradas y puntaje arcade para cumplir el requerimiento "sin puntuación competitiva".
- SM6 y Nanite deshabilitados a propósito (negro en materiales / exige SM6).

## Siguiente actualización — nivel 2 (anotado 28-10-2026)

- **Minijuego "cortar la red y salvar al pez"** (hoy `AQuibarRedRescate` corta la red con solo tocarla): cambiar el contacto por un minijuego corto
  (p. ej. pulsar Espacio/botón del mando al ritmo o mantener pulsado mientras una barra se llena, con `Cut_Net` de Quíbar sincronizada) y
  reutilizar los aparejos de `Angostura_Level2/Pesca`: si falla o se acaba el tiempo, el pez no se salva. Pensar versión táctil.
- Hoy los aparejos (`hilo_anzuelo_*`, `anzuelo_solo`) ya son peligrosos (`AQuibarPeligroPesca`): si el nadador se acerca, se lo llevan y se pierde.
- Pendiente de afinar tras jugar: distancia de agarre (`Margen`), altura de las columnas de rocas, textos del panel `WBP_QuibarAtrapado`
  (`Hud Caida` ya no está en disco; el panel usa textos reales en lugar de imágenes de texto).
