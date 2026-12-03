# 02 · Movimiento, ruta, carriles, entrada y cámara

> **26-10-2026 (2): YA NO HAY RUTA.** Se eliminó `RutaQuibar` del nivel; el movimiento es libre con `AddMovementInput` relativo a la cámara (Q/E o stick derecho la giran). Ver bitácora. Lo que sigue sobre splines/carriles es histórico.
>
> **26-10-2026 — Cambio a estilo Crash Bandicoot:** el avance ya no es automático. `LeerEjes` (llamada desde `ActualizarCarril`) lee teclado
> (W/S/A/D, flechas) y mando (stick izq., cruceta) con `GetInputAnalogKeyState` y rellena `EjeAdelante` (-0.5..1) y `EjeLateral` (-1..1); ambos son 0 mientras
> `Tropezando`. `AvanzarSpline` usa `Distancia += Dt * Velocidad * EjeAdelante` y `ActualizarCarril` lleva `OffsetLateral` a `EjeLateral*200` (continuo).
> `Carril` y `CambiarCarril` están obsoletos; las secciones siguientes que hablan de "3 carriles", "avanza solo" y la velocidad fija 550 describen el diseño anterior.

## Idea general

El personaje **no se controla con ejes**: avanza por una distancia sobre un spline central, y el jugador solo
elige carril y salta. Así no se desalinea en las curvas del camino irregular.

## `BP_RutaQuibar` (la ruta)

- 3 componentes `SplineComponent`: `Ruta` (centro), `RutaIzq`, `RutaDer`. 58 puntos cada uno.
- Variables `PuntosRuta`, `PuntosIzq`, `PuntosDer` (arrays de vectores): **semillas** del spline.
- `UserConstructionScript` → `ConstruirRuta` (centro) → `ConstruirLados` (izq/der) con `SetSplinePoints`
  (espacio World). Se ejecuta en el editor, así que el spline se ve al seleccionar `RutaQuibar` (`bDrawDebug` activo).
- Los splines están ≈ **150 cm sobre el suelo** (altura de salto); el jugador usa solo X/Y, así que sigue en el piso.
- Izquierda/derecha = centro ∓ 200 cm sobre la perpendicular horizontal, misma Z que el centro.
- `BP_RutaQuibar` ya **no** construye en BeginPlay (pisaría tus ediciones).

### Cómo editar la ruta

1. En el Esquematizador selecciona `RutaQuibar` → en Detalles elige el componente `Ruta`, `RutaIzq` o `RutaDer`.
2. Mueve/añade puntos del spline en el viewport. UE marca el spline como editado y **conserva** los cambios.
3. Mantén una cantidad de puntos parecida en los 3 splines (el avance se sincroniza por la **fracción** recorrida,
   así que largos distintos se compensan solos).
4. Para volver a la ruta calculada: pon `bSplineHasBeenEdited=false` en el componente y mueve el actor 1 cm y de vuelta
   (reejecuta el Construction Script), o cambia `PuntosRuta/Izq/Der`.
5. Guardar el nivel (`lvl1`) para persistir.

> Cuidado: la instancia del nivel puede guardar su **propia copia** de `PuntosRuta` que pisa la del Blueprint.
> Si el spline "no obedece" al Blueprint, resetea esa propiedad en la instancia.

## `BP_QuibarRunner` (el personaje)

Hijo de `BP_ThirdPersonCharacter_C`. Variables: `Ruta` (ref a `BP_RutaQuibar`), `Carril` (int -1/0/1),
`OffsetLateral` (float, -200..200), `Distancia` (float, cm recorridos), `Izq`/`Der` (obsoletas).

| Función | Qué hace |
|---|---|
| `IniciarRuta` | `GetActorOfClass(BP_RutaQuibar)` → guarda en `Ruta`. |
| `ConfigurarCamara` | `SetTargetArmLength(CameraBoom, 850)`. |
| `CambiarCarril(Delta)` | `Carril = Clamp(Carril + Delta, -1, 1)`. Llamada por las acciones de entrada. |
| `ActualizarCarril(Dt)` | `OffsetLateral = FInterpTo(OffsetLateral, Carril*200, Dt, 14)` (ease-out ≈ 0,2 s). |
| `AvanzarSpline(Dt)` | Ver abajo. Se llama en Tick tras `ActualizarCarril`. |
| `AutoCorrer(Dt)` | **Obsoleta** (steering anterior). No se llama. |

### `AvanzarSpline(Dt)` paso a paso

1. `Distancia += 550 * Dt` (velocidad de carrera 550 cm/s).
2. `frac = Distancia / LargoSplineCentro`; `dL = frac*LargoIzq`; `dR = frac*LargoDer`.
3. Posiciones `pc`, `pl`, `pr` con `GetLocationAtDistanceAlongSpline` (World) de cada spline.
4. Pesos `wR = Clamp(Offset*0.005, 0, 1)`, `wL = Clamp(-Offset*0.005, 0, 1)`.
5. `objetivo = pc + (pl-pc)*wL + (pr-pc)*wR` → el personaje se desliza entre splines al cambiar de carril.
6. Se escribe la **velocidad XY** del `CharacterMovement` = `(objetivo - posición)/Dt`, conservando la Z
   (así siguen funcionando gravedad, salto, suelo y colisiones).
7. Yaw del actor = yaw de `GetRotationAtDistanceAlongSpline` del spline central.
8. `AddMovementInput(ActorForward, 0.05)` solo para que haya **aceleración ≠ 0**: el `ABP_Unarmed` de la plantilla
   solo entra en "Walk/Run" con `GroundSpeed>0.01 AND CurrentAcceleration≠0`; sin esto el personaje se ve tieso.

### Ajustes del `CharMoveComp` (en `BP_QuibarRunner`)

`bOrientRotationToMovement=false`, `GroundFriction=0`, `BrakingDecelerationWalking=0`, `MaxWalkSpeed=1500`
(solo techo; la velocidad real la manda `AvanzarSpline`), `jumpZVelocity=700`, `gravityScale=1.6`, `airControl=0.5`.

### Parámetros rápidos de ajuste

| Quiero cambiar… | Dónde |
|---|---|
| Velocidad de carrera | `AvanzarSpline`: el `550.0` del `Dt * 550`. |
| Ancho de carril | `ActualizarCarril`: el `200.0` de `Carril*200` **y** las semillas `PuntosIzq/Der` (o editar los splines). |
| Rapidez del cambio de carril | `ActualizarCarril`: `InterpSpeed 14`. |
| Altura del salto | `jumpZVelocity` / `gravityScale` del `CharMoveComp`. |

## Entrada (`Content/Quibar/Input`)

`IMC_Quibar` (prioridad 0, lo añade `BP_QuibarPlayerController.ConfigurarEntrada`):

| Acción | Teclas / botones |
|---|---|
| `IA_Jump` (plantilla) | Espacio, A del mando, clic izquierdo, **toque** |
| `IA_Izquierda` | A, ←, D-pad izquierda |
| `IA_Derecha` | D, →, D-pad derecha |

En el EventGraph del runner, `Started` de `IA_Izquierda/Derecha` llama `CambiarCarril(-1/+1)` (**un toque = un carril**).
Para el kiosco táctil falta un control de **un solo botón**/gesto (ver pendientes).

### Tipos de mando (03-12-2026)

Todos entregan las mismas teclas `Gamepad_*`; el juego no distingue el modelo.

| Mando | Quién lo lee | Requisito en el PC |
|---|---|---|
| Xbox y compatibles XInput | Unreal | Ninguno |
| PS4, PS5, Switch y genéricos reconocidos | `QuibarMandos` (C++, SDL3) | Ninguno (`SDL3.dll` va con el juego) |
| PS3 original | Unreal | DsHidMini instalado (modo XInput) |

Un genérico que SDL3 no reconozca queda anotado en el log (`LogQuibarMandos`) y no se usa.
Sin vibración en los mandos leídos por SDL3. Prueba automática: `Quibar.Mandos.Traduccion`.

## Cámara

- Pitch del control: **-30°**, yaw -90° → `BP_QuibarPlayerController.ConfigurarEntrada` (`MakeRotator`, pin Pitch).
- Distancia del brazo: **850 cm** → `BP_QuibarRunner.ConfigurarCamara`.
- Estilo "Temple Run": más atrás para ver el camino por delante. Para más altura sube el pitch (≈ -35°); para ver más camino sube la distancia (≈ 1000).
- El `SpringArm`/`Camera` son de la plantilla; no se tocan, se ajusta en runtime.

## Cambiar el modelo del personaje

Cuando llegue el modelo de Quíbar: en `BP_QuibarRunner` cambiar la malla y el AnimBP del componente `CharacterMesh0`.
Si el nuevo AnimBP usa otras condiciones que `GroundSpeed`/`Acceleration`, revisar el punto 8 de `AvanzarSpline`.
La cápsula (`CollisionCylinder`) y los offsets de la malla pueden requerir ajuste.

## Obstáculos, tropiezo y caída

Sin Game Over ni vidas. El contador de gotas no cambia en ningún caso.

**Obstáculos** (`Obstaculo_roca*`, `Obstaculo_tronco*`, `Obstaculo_doble*`, `Salto_tronco_completo*`, con/sin `V2_`): etiqueta **`Obstaculo`**,
colisión convexa en la malla y `bGenerateOverlapEvents`. **No bloquean**: en `BeginPlay` el runner llama a `PrepararObstaculos`, que recorre los actores con la
etiqueta `Obstaculo` y les aplica `SetCollisionProfileName("OverlapOnlyPawn")` (Pawn = Overlap, resto Ignore).
> Por qué en runtime: fijar el perfil o las respuestas por canal desde las herramientas MCP (reflexión) **no** actualiza las respuestas reales; en PIE los obstáculos seguían
> bloqueando (el personaje se quedaba pegado y luego "saltaba" adelante). Solo la llamada `SetCollisionProfileName` funciona.
Para añadir un obstáculo nuevo basta con etiqueta `Obstaculo` + colisión simple en la malla.

**Choque (`Tropezar`)**: `ActorBeginOverlap` del runner (etiqueta `Obstaculo`) o `RevisarCaida` (bloqueo). No hay teletransporte:
1. `Tropezando = true` (evita re-disparar mientras dura), `DisableInput` del peón (no se puede cambiar de carril ni saltar), `Velocidad = -900` (rebote hacia atrás),
   anim `MM_HitReact_Front_Hvy_01` (single node en la malla) y **parpadeo** de la malla (`Parpadear`, timer en bucle cada 0,25 s alterna `SetVisibility` (≈ 2 parpadeos por segundo, por debajo del límite de 3 destellos/s recomendado para fotosensibilidad)). Sin mensaje en pantalla.
2. `FinRebote` (0,5 s): `Velocidad = 0` (≈ 450 cm de retroceso en total).
3. `FinTropiezo` (1,0 s): `Velocidad = 550`, `SetAnimInstanceClass(ABP_Unarmed_C)` (vuelve a correr) y `EnableInput` (se puede volver a mover).
4. `FinGracia` (1,05 s): `Tropezando = false`. **Sin inmunidad**: si no esquivas, vuelves a chocar con el mismo obstáculo.
5. `FinParpadeo` (1,6 s): limpia el timer de `Parpadear` y deja la malla visible (el parpadeo continúa ~0,6 s después de volver a correr).
`AvanzarSpline` usa la variable `Velocidad` (antes 550 fijo; valor por defecto 550).

**Zanja / caída (`Caer`)**: el actor `Abismo_zanja` (TriggerBox, etiqueta `Abismo`, caja X ±350, Y ±40 centrada en y = -18060 sobre la `Fondo_zanja`) dispara
`Caer` desde `ActorBeginOverlap` **solo si el personaje no salta lo bastante alto** (25-10: ya no se usa `IsFalling`, que dejaba pasar a quien estaba en el aire por cualquier motivo; ahora se salva si `Z del actor > Z del disparador + ZMinSaltoZanja` (70; en la zanja 1 el disparador está en z=250 y de pie el Z es ≈277, así que hay que subir ≈40 cm; es relativo para valer en cualquier altura del terreno), si no cae): hay que saltar antes de entrar. **Hay 3 caídas:** (la 3ª, `Abismo_pasarela`, es el hueco de las tablas 25 y 26 de la pasarela, entre `Pina_095` y `Pina_096`: TriggerBox en (88,-40250,162), caja 350/52/150).

**Detalle de las zanjas:** `Abismo_zanja` (y≈-18060) y `Abismo_zanja_001` (TriggerBox etiqueta `Abismo`, en (535,-27880,-19), caja 350/40/150, sobre `Fondo_zanja_001` en y≈-27860). Las compuertas de reciclaje se movieron a después de cada zanja para no quedar pegadas: `Compuerta_01` y=-19100, `Compuerta_02` y=-28700. También llama a `Caer` `RevisarCaida`
(Z del actor < Z de la ruta − 500). La caída es **animada por script, sin física** (con física a veces se quedaba "volando" o la cápsula cruzaba el hueco):
1. `Tropezando = true`, Tick del actor apagado, `StopMovementImmediately`, `MOVE_None`, cápsula `NoCollision`, anim `MM_Fall_Loop` (loop).
2. La cámara (`FollowCamera`) se desacopla con `DetachFromComponent` (KeepWorld): **no sigue** al personaje.
3. `AnimarCaida` (timer en bucle cada 0,02 s): `VelCaida += 30`, el actor baja `VelCaida·0,02` cm por paso y la cámara sube 3 cm por paso mirando al personaje (`FindLookAtRotation`); se ve el inicio de la caída sin mostrar el vacío.
4. A 1,6 s `Reaparecer`: limpia el timer, `Distancia − 600`, teletransporta a la ruta, `Carril = 0`, `OffsetLateral = 0`, cápsula `QueryAndPhysics`, `ABP_Unarmed_C`, `MOVE_Walking`,
   re-adjunta la cámara al `CameraBoom` (socket `SpringEndpoint`, SnapToTarget), reactiva el Tick e inicia **3 parpadeos** (`Parpadear` cada 0,25 s, `FinParpadeo` a 1,5 s).
Sin mensaje en pantalla. Para otra zanja: duplicar `Abismo_zanja` (conserva la etiqueta `Abismo`), ajustar posición/`BoxExtent`; el disparador debe quedar justo sobre el hueco.

**Bloqueo**: `RevisarCaida` también llama a `Tropezar` si la distancia XY al punto de la ruta supera `|OffsetLateral| + 300` (algo físico frena la cápsula; evita que `Distancia` crezca y el personaje "salte" adelante).

**Importante**: el `EventTick` limita el Dt con `Min(DeltaSeconds, 0.05)`; sin eso, el primer frame tras reactivar el Tick tiene un Dt enorme y `AvanzarSpline` (velocidad = diff/Dt) casi no mueve al personaje.
Se descartó el ragdoll (se veía como un desmayo).
- **Trampa de nodos puros (Reaparecer)**: un nodo puro (`GetDistancia`, `Max`, `+`) se **re-evalúa en cada uso**. La posición de reaparición debe leer `Distancia` *después* de `SetDistancia`; si reutiliza el nodo `Max(Distancia − 600)`, vuelve a restar 600 (teletransporte a −1200 con `Distancia` en −600), `RevisarCaida` ve un "bloqueo" de ~600 cm y dispara un tropiezo justo al reaparecer.
- Variable `Choques` (int): cuenta cuántas veces se ejecuta `Tropezar`; útil para verificar en PIE que no hay choques fantasma.

> **26-10-2026 (3):** las vallas llevan paredes invisibles (`ParedInvisible_*`, carpeta `Angostura_Level1/ParedesInvisibles`) para que el jugador no salga del pasillo. Si se mueven vallas, regenerar o mover las paredes.

> **22-11-2026 — caída del nivel 1 la gestiona `AQuibarGuardianCaida` (C++).** Ya no se usa el umbral `Z < PosSegura − 100` de `RevisarCaida` (disparaba falsas caídas en cuestas y reaparecía en bucle): el `Caer` de esa rama está desconectado. El guardián detecta la caída (en el aire y > 450 cm bajo el último suelo pisado), quita 1 vida, elige un punto firme del historial (retrocede más a cada caída repetida en 25 s) y reutiliza `Caer`/`Reaparecer` del runner escribiendo `PosSegura`. Detalle en `PLAN_DE_ACCION.md` (22-11-2026).

## Cámara: prueba estilo Crash Bandicoot (27-10-2026, revertida)

- Se probó pitch -18° y brazo 460 cm (más baja y cerca); el usuario pidió volver a la cámara anterior: **pitch -30° (`BP_QuibarPlayerController.ConfigurarEntrada`) y brazo 550 cm (`BP_QuibarRunner.ConfigurarCamara`)**. Los cambios por MCP no llegaron a disco (los `.uasset` no se modificaron), así que en disco siempre estuvo la cámara original.
- El padre `BP_ThirdPersonCharacter` es de la plantilla (no se toca). Si se vuelve a intentar un estilo Crash: ajustar esos dos valores y, opcionalmente, retraso de cámara (`bEnableCameraLag`) en `ConfigurarCamara`.
