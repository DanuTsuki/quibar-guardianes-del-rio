# 07 · Observaciones del profesor y plan de mejora

Fecha: 21-10-2026. Origen: retroalimentación del profesor + conversación del equipo.
Este documento **convierte cada observación en tareas concretas**. Lo que se acepte pasa a `06_ESTADO_Y_PENDIENTES.md`
y a la bitácora de `PLAN_DE_ACCION.md`.

> **Diagnóstico general del profesor:** vamos atrasados; no se entiende de qué trata el juego ni dan ganas de jugarlo;
> falta un objetivo claro; hay que avanzar más y poner más esfuerzo para que sea jugable de verdad.

---

## 0. Decisiones tomadas (prevalece lo que pide el profesor)

Varias ideas nuevas contradicen el CLAUDE.md original ("sin Game Over, sin vidas, sin puntaje competitivo, un botón").
**Decisión del equipo:** las observaciones del profesor mandan; nos ajustamos a ellas y se actualizan los docs/CLAUDE.md en consecuencia.

| Tema | Decisión | Estado |
|---|---|---|
| Vidas | **3 corazones**; cada tropiezo quita 1. Hay Game Over (ver §7 para qué pasa a 0). | Decidido. Implementar después de mostrar avance la próxima semana. |
| Tiempo límite | Contra reloj: hay un tiempo máximo para completar el nivel. Si se acaba, se pierde. Variante en estudio: Quíbar se detiene "cansado" a mitad de camino. | Decidido: al agotarse, Quíbar se detiene cansado a mitad del camino (ver §7). |
| Tabla de posiciones | **Global** entre todos los visitantes del kiosco, persistente, por tiempo (más rápido = más arriba). Objetivo: que vuelvan a ver si siguen en la tabla e incentivar la visita al centro. | Decidido. |
| Dificultad | Se elige al escoger nivel. | Decidido. |
| Mando | **Entrada oficial y opcional**, no solo de prueba: puede que el kiosco use solo mando. Soportar táctil, teclado y mando en paralelo. | Decidido. |

Implicancias para el CLAUDE.md: reemplazar "Sin Game Over, sin vidas, sin puntaje" por el nuevo diseño (corazones, tiempo, tabla) y
actualizar "interacción mínima / un solo botón" a "táctil + mando".

> Nota técnica: el proyecto sigue siendo 100 % offline. "Global" significa compartida por todas las sesiones del kiosco
> (archivo `SaveGame`/JSON persistente junto al ejecutable), no en línea. Si hubiera varios kioscos que compartir, habría que
> definirlo aparte (carpeta de red o exportación manual).

---

## 1. Objetivo claro del juego (prioridad máxima)

**Problema:** "No se entiende de qué trata ni dan ganas de jugarlo."

**Propuesta de narrativa (una frase que se entienda en 5 segundos):**
> *"Ayuda a Quíbar a limpiar el río Maule: recoge piñas del pino, junta la basura y llévala al tarro antes de que se acabe el tiempo."*

Tareas:
- [ ] Pantalla de inicio (attract) con título, personaje y 1 línea de objetivo + botón grande "Jugar".
- [ ] Mini-intro de 3–5 s o carteles en el camino que expliquen la misión (sin texto largo).
- [ ] HUD con **objetivo visible**: barra de progreso del recorrido, contador de piñas, contador de basura (ej. 7/12), temporizador.
- [ ] Final con recompensa visible (animación de depositar la basura, río más limpio, ficha educativa de la Pocha).
- [ ] Probar con 3–5 personas ajenas al equipo: ¿entienden qué hacer sin explicación?

## 2. Más ritmo y ganas de jugar (referencia: Crash Bandicoot)

- [ ] Aumentar velocidad base (hoy 550 en `AvanzarSpline`) y que **acelere gradualmente**; probar 800–1000.
- [ ] Recorrido más largo y variado: tramos (bosque, puente, ribera), cada uno con su ritmo.
- [ ] Alinear con la referencia Crash: cámara trasera cercana, obstáculos en patrones, recolectables que guían el camino, "tropiezos" cómicos, cajas/trampas.
- [ ] Reunir 3–4 videos de referencia de Crash (tramos de persecución/corrida) y anotar qué copiar: patrones, cámara, ritmo.
- [ ] Sesión dentro de 2–3 min: calibrar longitud × velocidad para que quepa.

## 3. Obstáculos, trampas y plataformas móviles

**Regla del profesor:** los obstáculos **no deben empujarte hacia atrás** (parece daño). Usar **animación de tropiezo**.

- [x] **Quitar el empuje hacia atrás** (hecho: `Tropezar` pone `Velocidad=0`): localizar en el Blueprint (obstáculo o `BP_QuibarRunner`) donde se aplica el retroceso/launch/impulso al chocar y eliminarlo. El avance por spline nunca debe disminuir su `Distancia`.
- [ ] Nueva reacción al chocar: anim. de tropiezo (~0.8 s) + parada o ralentización breve que cuesta **tiempo** (no posición) + `QuitarVida` (−1 corazón) + invulnerabilidad corta; luego continúa hacia adelante.
- [ ] Conseguir/crear anim. de tropiezo (Mixamo o similar, con aprobación para descargar) y montarla en el AnimBP como montage.
- [ ] Tipos de obstáculo: troncos (saltar), rocas (esquivar carril), ramas bajas, trampas simples.
- [ ] **Plataformas móviles** (sobre agua/puente): `BP_PlataformaMovil` con movimiento de ida y vuelta (timeline), sincronizada con el avance del jugador.
- [ ] **Quitar la rama que está en el camino** (observación explícita; está en el nivel `lvl1`).
- [ ] Patrones de obstáculos por dificultad (ver §10).

## 4. Entorno vivo: vallas, animales y aves

- [~] **Vallas** a ambos lados del camino para limitar el trayecto (mallas modulares, sin Nanite, instancias con `M_Kiosco_Base`).
- [ ] **Animales a los costados** (zorro, conejo, pudú, huemul, etc. de fauna local): modelos simples con animación en bucle; al pasar el jugador reaccionan (huyen/miran).
- [ ] **Aves con Niagara**: bandada que vuela al pasar cerca. Cuidar costo: pocas partículas, sin simulación GPU pesada, usar mallas/sprites simples. Medir `stat gpu`.
- [ ] Los árboles están bien: no tocar.

## 5. Coleccionables: piña del pino en vez de gotas

- [ ] **Tomar fotos de una piña real** (varios ángulos) para referencia/textura.
- [ ] Crear modelo 3D simple (low-poly, ~300–800 tris) de la piña: Blender o fotogrametría simple; textura propia.
- [ ] Reemplazar la malla en `BP_Recolectable` y **re-crear las instancias** del nivel (regla de CLAUDE.md: guardan valores viejos).
- [ ] Actualizar HUD (`Img_Moneda`) con icono de piña y el texto "Piñas".
- [ ] Renombrar el concepto en docs (`03_RECOLECTABLES_Y_HUD.md`).

## 6. Mecánica de basura y tarro (idea del equipo)

Conversación: recoger basurilla en el camino como coleccionable especial y depositarla en un tarro de basura; el tarro está al final, con animación de tirar las cosas.

Desarrollo:
- [ ] `BP_Basura`: coleccionable especial (botella, bolsa, lata) distinto visualmente de la piña. Suma a `Basura` en el Game Instance.
- [ ] Tarro de basura al final del recorrido (`BP_TarroBasura`) en la zona de la Pocha / mirador.
- [ ] **Animación final**: al llegar, Quíbar lanza cada pieza recogida al tarro (tantas como juntó, con timer corto entre cada una, sonido y partículas); mostrar "¡Limpiaste X piezas!".
- [ ] Opcional: tarros intermedios como "checkpoint" que depositan lo recogido y suman progreso.
- [ ] Modo "limpiar el lugar": el entorno se ve más limpio según la basura recogida (menos basura decorativa en la ribera).
- [ ] Mensaje educativo breve vinculado (tiempo de degradación, cuidado del río) desde `contenidos_educativos.json`.

## 7. Tiempo, vida y tabla de posiciones

### Problema de diseño detectado en la conversación del equipo

Si vidas y tiempo solo dependen de **chocar**, son redundantes: chocar 3 veces te elimina, y chocar una vez ya te puede hacer
perder por tiempo, así que uno de los dos sobra. Para que ambos tengan sentido, **cada sistema debe tener su propia fuente**:

| Sistema | Qué lo reduce | Qué lo cuida/recupera |
|---|---|---|
| **Corazones** (3) | Tropezar con obstáculo, caer de plataforma/puente, trampas | Corazón recolectable en el camino |
| **Tiempo** | Ir lento: tropiezo con parada breve (~1 s), esperar plataformas móviles, resolver puzzles/eventos, tomar rutas largas | Relojes/bonus de tiempo, tomar el carril rápido, saltar bien |

Con esto, un tropiezo cuesta **un corazón y tiempo** (distinto efecto) y además existen causas de pérdida de tiempo que no son choques:
- [ ] **Eventos/puzzles a mitad del nivel con presión de tiempo** ("que tengas que hacer rápido"): ej. abrir una compuerta pulsando una secuencia, elegir el tarro correcto, cruzar antes de que baje el nivel del agua.
- [ ] **Plataformas móviles**: si llegas mal sincronizado, esperas.
- [ ] **Rutas alternativas**: carril corto con trampas vs. carril largo seguro.
- [ ] **Bonus de tiempo** recolectables (reloj/gota dorada) para compensar.

### Regla de diseño: sin fuentes de demora no se puede perder por tiempo

El juego avanza solo a velocidad constante, así que **el tiempo que tardas en llegar es siempre el mismo** salvo que algo te detenga.
Por eso el timer solo tiene sentido si existen elementos que te hacen demorar. Mientras no estén, el tiempo límite es imposible de incumplir.
Por tanto, **los puzzles/eventos con parada pasan al mínimo jugable** (ya no son opcionales), junto con el timer:

- [ ] **Compuertas-puzzle (obligatorio, 2–3 por nivel):** el corredor se detiene ante una compuerta/obstáculo grande y el tiempo sigue corriendo hasta resolver un reto corto (≤ 10–15 s si se hace bien). Ejemplos simples y aptos para táctil/mando:
  - Elegir el tarro correcto (orgánico / plástico / vidrio) para un residuo mostrado.
  - Repetir una secuencia corta de 3 símbolos (ej. hoja–gota–piña).
  - Pulsar el botón en la zona verde de una barra que oscila (timing).
  - Si fallas, el reto se repite o se te quita un corazón (decidir) y pierdes más segundos: ahí está la demora.
- [ ] **Tropiezo** (§3): parada breve, ya cuesta ~1 s.
- [ ] **Plataformas móviles** (§3): si no estás sincronizado esperas el siguiente ciclo (2–4 s).
- [ ] **Ruta larga vs. ruta corta:** carril corto con trampas, carril seguro más largo.
- **Calibración del tiempo límite:** `TiempoLimite ≈ (recorrido sin fallos + suma de puzzles resueltos al primer intento) × 1.3`. Así
  quien se equivoca en varios puzzles o tropieza mucho **sí** pierde por tiempo, y quien juega bien llega con margen. Medir con jugadores reales y ajustar por dificultad.

### Timer
- [x] Temporizador visible en el HUD (cuenta regresiva, 90 s por ahora). Falta tiempo por dificultad.
- [ ] El tiempo total real también alimenta la tabla (ver abajo).
- [ ] Qué pasa al agotarse (elegir una; dejar la otra como alternativa):
  - **A.** Pierdes: pantalla de fin con opción de reintentar (como pide el profesor).
  - **B.** (elegida e implementada) Quíbar se detiene "cansado" a mitad del camino, mensaje en pantalla y reinicio a los 6 s. Falta animación de agotamiento.
- [ ] Mostrar aviso visual/sonoro cuando queden ~10 s.

### Vida / corazones
- [x] (implementado, falta probar) 3 corazones en HUD. Cada tropiezo quita 1 y reproduce la animación de tropiezo (sin retroceso, ver §3), con breve invulnerabilidad (~1.5 s) para no perder dos seguidos.
- [ ] Corazón recolectable que repone 1 (máx. 3).
- [ ] Con 0 corazones: fin de partida con animación de Quíbar agotado y opción de reintentar. Definir si reinicia el nivel o desde un checkpoint.
- [ ] Las variables van en `BP_QuibarGameInstance` (`Vidas`, `TiempoRestante`); el obstáculo llama a `QuitarVida`, que dispara el fin si llega a 0.
- [ ] **Pendiente de la próxima semana:** mostrar el avance al profesor y recién ahí implementar vidas (acuerdo del equipo); mientras tanto avanzar obstáculos con tropiezo y timer.

### Tabla de posiciones (global)
- [ ] Guardar los mejores tiempos de **todos los visitantes** en un `SaveGame` persistente (o JSON junto al `.exe`); más rápido = más arriba. No se borra al reiniciar el juego ni por inactividad.
- [ ] Solo entran partidas **completadas** (llegar a la meta); perder por tiempo o vidas no registra.
- [ ] Pantalla de resultados: tu tiempo, tu posición, top 10; ingreso de iniciales/apodo con botones grandes (táctil y mando).
- [ ] Tabla separada por dificultad (para que el tiempo sea comparable).
- [ ] Pantalla de inicio (attract) que muestre el top 3 para llamar a competir y a volver.
- [ ] Reset de la tabla solo para el personal (combinación oculta o archivo).
- [x] Moderación de nombres (02-12-2026): apodo de máximo 3 letras + filtro de groserías (`QuibarFiltroNombres.h`).
- [ ] Respaldo: copia del archivo para no perder el ranking si falla el PC.

## 8. Cámara de caída

La cámara de caída ya está bien. Ajustes pedidos:
- [ ] Hacer que **el personaje desaparezca** durante la caída (ocultar mesh al salir del mapa).
- [ ] **Alargar unos segundos** la toma de caída antes de reiniciar/reaparecer.

## 9. Audio

- [ ] Música de fondo (cualquier librería libre de derechos; solo se usa en el centro de visitantes). Pedir aprobación para descargar.
- [ ] Efectos: salto, recolección de piña, recoger basura, tropiezo, agua, tarro, aves.
- [ ] **Formato WAV** para todos los audios (requisito del profesor).
- [ ] Cue/mezcla: música a volumen moderado; revisar volumen en el kiosco.

## 10. Niveles, dificultad y nuevos modos

- [ ] **Selector de nivel** con **cambio de dificultad** (velocidad, densidad de obstáculos, tiempo límite, cantidad de basura).
- [ ] Nivel 1: Angostura (actual). 
- [ ] **Nivel de agua (idea):** salvar un pez de redes de pesca — mapa acuático, esquivar/cortar redes, llevar al pez a aguas limpias. Definir alcance: ¿nivel completo o minijuego extra?
- [ ] **Puzzles**: mini-retos simples (ordenar piezas, elegir el residuo correcto para cada tarro: reciclaje). Evaluar si caben en 2–3 min o van como pantalla de bonus al final.
- [ ] **Trampas y corazones** como parte del diseño de nivel (ver §3 y §7).

## 11. Pruebas

- [ ] **Mando como entrada oficial y opcional** (puede que el kiosco use solo mando): mapeo de carriles, salto, selección de nivel/dificultad, ingreso de iniciales en la tabla y reinicio; navegación de toda la UI con mando (foco en botones UMG).
- [ ] Probar los tres esquemas por separado y en paralelo: táctil, teclado y mando; sin conflictos entre ellos.
- [ ] Probar con teclado y pantalla táctil reales (aún no verificados, ver `06`).
- [ ] Medir FPS en el PC del kiosco (`stat fps`, `stat unit`, `stat gpu`) tras añadir animales/Niagara/vallas.
- [ ] Test de usuarios nuevos: ¿entienden el objetivo? ¿quieren repetir?

---

## Priorización sugerida (por estar atrasados)

| Orden | Bloque | Por qué |
|---|---|---|
| 1 | §0 decisiones + §1 objetivo claro | Sin objetivo no hay juego; desbloquea el resto. |
| 2 | §3 obstáculos con tropiezo + quitar rama | Ya estaba pendiente y es crítica para la jugabilidad. |
| 3 | §2 velocidad/ritmo + §7 timer | Cambio rápido con gran impacto en "ganas de jugar". |
| 4 | §5 piña + §6 basura y tarro | Da identidad y objetivo concreto (la mecánica central). |
| 5 | §4 vallas, animales, aves | Dinamismo visual. |
| 6 | §9 audio + §8 cámara de caída | Pulido barato y efectivo. |
| 7 | §7 tabla de posiciones + vidas | Después de definir lo del §0. |
| 8 | §10 niveles/dificultad, puzzles, nivel de agua | Alcance extra si hay tiempo. |
| 9 | §11 pruebas con mando y kiosco | Continuo, cierre antes de entrega. |

## Respuestas del equipo (24-10-2026)

1. **Tiempo agotado:** opción B. Quíbar se detiene cansado a mitad del camino (animación de agotamiento + fin). *Pendiente menor:* qué pasa con 0 corazones (se propone lo mismo: se detiene agotado, así hay un solo final de derrota).
2. **Coleccionable principal: la piña del pino** (reemplaza las gotas y es el contador del HUD). **La basura** es un coleccionable de limpieza que mejora el ambiente y se deposita en el tarro; no es el contador principal. Actualizar la frase de misión en §1 en consecuencia: "recoge piñas y limpia el camino llevando la basura al tarro".
3. **Nivel de agua (pez y redes):** se hará, pero en un punto posterior del desarrollo, después del Nivel 1 jugable.
4. **Entrega: lo más pronto posible** y vamos atrasados, así que hay que seguir desarrollando sin parar y recortar alcance (ver abajo).
5. **Assets:** por ahora usar **librerías** (modelos, animaciones, audio WAV libres); mejorar o reemplazar por assets propios a futuro. Toda descarga se aprueba antes (regla 8 del CLAUDE.md) y se anota la fuente y licencia.

### Alcance para la entrega cercana (mínimo jugable)

Dentro: objetivo claro + pantalla de inicio, velocidad/ritmo, obstáculos con tropiezo (sin empuje hacia atrás), quitar la rama, 3 corazones, timer con final "cansado" **más compuertas-puzzle simples que hagan perder tiempo (sin ellas el timer no sirve)**,
piñas y basura con tarro final, vallas, música y efectos (WAV), cámara de caída ajustada, tabla de posiciones global, mando.

Después de la entrega: nivel de agua, puzzles más elaborados, plataformas móviles avanzadas, selector de dificultad completo, aves con Niagara y
animales (si el tiempo no alcanza, empezar por vallas y 1–2 animales simples), modelos propios en vez de librerías.

## Cambio de jugabilidad (26-10-2026): estilo Crash Bandicoot

Aprobado y solicitado por el docente. El juego deja de ser un auto-runner en línea recta: Quíbar **avanza, retrocede y se mueve a los lados con libertad**
dentro de un pasillo limitado por las vallas, lo que da sentido al tiempo límite y abre espacio a más puzzles y a mecanismos de subida para recoger cosas.
Detalle técnico en `02_MOVIMIENTO_Y_RUTA.md`. Esto vuelve **opcionales** las compuertas-puzzle como única fuente de demora (§7): ahora el propio jugador
decide su ritmo. Pendiente: entrada táctil (joystick virtual), plataformas de subida, recalibrar `TiempoLimite`.
