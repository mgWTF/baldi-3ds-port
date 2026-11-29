# Baldi's Basics 1.4.3 → 3DS: estados y constantes

Analizado de:
- `Assets/Scripts/Core/GameControllerScript.cs` (667 líneas)
- `Assets/Scripts/NPCFunctions/BaldiScript.cs` (172 líneas)
- `Assets/Scripts/PlayerFunctions/PlayerScript.cs` (266 líneas)
- `Assets/Scripts/Core/UI/MathGameScript.cs`
- `Assets/Scripts/NPCFunctions/PrincipalScript.cs`
- `Assets/Scene/School.unity` (bloques `&21218`, `&21229`, `&21340`)

> Importante: los valores `public` no inicializados en los `.cs` vienen serializados en `School.unity`. Las constantes de abajo son las reales, leídas del YAML de la escena.

---

## 1. Constantes exactas

### Baldi (`&21340`, GUID `d795d0141e7c351478f079d507f5536d`)

| Campo | Valor | Uso |
|---|---|---|
| `baseTime` | `3` | Retardo inicial antes del primer `Move()` |
| `speed` | `75` | Velocidad del NavMeshAgent **solo durante los 10 FixedUpdate** del golpe de regla |
| `baldiSpeedScale` | `0.65` | Divisor en la fórmula de ira |
| `baldiWait` | `3` (inicial) | Retardo entre golpes; lo recalcula `GetAngry()` |
| `baldiAnger` | `0` (inicial) | Ira acumulada, mínimo 0.5 |
| `baldiTempAnger` | `0` | Ira temporal, decae `0.02/s` |
| `vibrationDistance` | `50` | Rumble (código presente pero el `motorLevel` calculado no se usa) |
| `angerRate` | `0.01` | Ira por tick en endless |
| `angerRateRate` | `0.00025` | Incremento de `angerRate` por tick |
| `angerFrequency` | `1` s | Periodo del tick endless |
| `timeToMove` / `coolDown` / `timeToAnger` | `0` | Contadores en runtime |
| `endless` | `0` | Lo activa `GameController.Start()` si `mode == "endless"` |

**Fórmula de ira** (textual del decompile):

```csharp
baldiWait = -3f * baldiAnger / (baldiAnger + 2f / baldiSpeedScale) + 3f;
```

Con `baldiSpeedScale = 0.65`:

| `baldiAnger` | `baldiWait` |
|---:|---:|
| 0.5 (mínimo) | 2.5806 s |
| 1 | 2.2642 s |
| 2 | 1.8182 s |
| 3 | 1.5190 s |
| 5 | 1.1429 s |
| 10 | 0.7059 s |
| 20 | 0.4000 s |
| 100 | 0.0896 s |

Así que la ira **nunca baja** en modo historia (salvo el `-1` del final de endless) y el intervalo tiende asintóticamente a 0.

### Player (`&21229`, GUID `264081f6c2d188b40bd7c264caa6074f`)

| Campo | Valor |
|---|---|
| `walkSpeed` | `10` |
| `runSpeed` | `16` |
| `slowSpeed` | `4` (declarado, **no usado** en este script) |
| `maxStamina` | `100` |
| `staminaRate` | `10` (/s, drenaje y regeneración) |
| `initGuilt` | `3` (declarado, no usado directamente) |
| `mouseSensitivity` | `1` |
| `principalBugFixer` | `0` en escena → `1` en `Start()` |
| `flipaturn` | `0` en escena → `1f` en `Start()` |

- Stamina: drena 10/s corriendo, se clampa en **-5**, regenera 10/s parado.
- `guilt` se guarda como **el máximo** entre el valor nuevo y el actual, junto con `guiltType`; decae 1/s.
- `sweepingFailsave = 1f` → mantener `sweeping` / `hugging` 1 s tras salir del trigger.

### GameController (`&21218`, GUID `28fa0f0ef0a850d40a3c102e4689cb58`)

| Campo | Valor |
|---|---|
| `itemSelectOffset` | `b0ffffff d8ffffff 00000000` → **[-80, -40, 0]** px |
| `itemSelectPosition` | `0` |
| `gameOverDelay` | `0.5f` (en `Start()`) |
| `ExitGameScene` | `MainMenu` |
| `GameOverScene` | `GameOver` |
| `item[]` | `[0,0,0]` |
| `notebooks` / `failedNotebooks` | `0` |
| `exitsReached` | `0` |

IDs de item (índice = `itemNames[]`):

| ID | Nombre |
|---:|---|
| 0 | Nothing |
| 1 | Energy flavored Zesty Bar |
| 2 | Yellow Door Lock |
| 3 | Principal's Keys |
| 4 | BSODA |
| 5 | Quarter |
| 6 | Baldi Anti Hearing and Disorienting Tape |
| 7 | Alarm Clock |
| 8 | WD-NoSquee (Door Type) |
| 9 | Safety Scissors |
| 10 | Big Ol' Boots |
| 11 | Teleportation Teleporter |

Detalles de uso:
- Zesty Bar → `stamina = maxStamina * 2` (200).
- Yellow Door Lock → raycast tag `SwingingDoor`, distancia ≤ 10 → `LockDoor(15f)`.
- Keys → raycast tag `Door`, ≤ 10 → desbloquear y abrir.
- Quarter → raycast `BSODAMachine`/`ZestyMachine`/`PayPhone`, ≤ 10.
- Anti-hearing tape → `ActivateAntiHearing(30f)`.
- Alarm Clock → `baldi.Hear(pos, 8f)`.
- Boots → 15 s de inmunidad (`player.bootsActive`).
- Teleporter → `Random.Range(12,16)` teleports, `baseTime = 0.2f`, factor `1.1f`.

---

## 2. Mapa de estados global (`GameControllerScript`)

 Estados booleanos: `learningActive`, `spoopMode`, `finaleMode`, `gamePaused`, `gameOver`, `flipped`. Modo: `story` | `endless`.

```
 [Warning] → [MainMenu] → [School: START]
                              │
                  baldiTutor activo, 7 NPCs OFF,
                  schoolMusic ON, itemSelected=0
                              │
                    ┌─────────┴──────────┐
                    │                    │
            recoger cuaderno      responder mal
            (MathGame)            (CheckAnswer)
                    │                    │
                    │            GetAngry() → ActivateSpoopMode()
                    │            • baja 4 salidas
                    │            • ON: Baldi, Principal, Crafters,
                    │              Playtime, GottaSweep, Bully, 1stPrize
                    │            • OFF: balanceTutor
                    │            • aud_Hang, para learnMusic/schoolMusic
                    │                    │
                    └─────────┬──────────┘
                              │
                    notebooks == 7 (story)
                              │
                    ActivateFinaleMode() → suben 4 salidas
                    aud_AllNotebooks (vol 0.8)
                              │
                    ExitReached() ×1 → luz roja, aud_Switch, MachineQuiet loop
                    ExitReached() ×2 → vol 0.8, MachineStart loop
                    ExitReached() ×3 → MachineRev → MachineLoop
                              │
                       [Results] / [Secret]

  Cualquier momento: contacto con Baldi → player.gameOver = true
    → timeScale 0, gameOverDelay 0.5 - 0.5*unscaledDt
    → farClipPlane = delay*400, aud_buzz
    → 1 s después → [GameOver]  (guarda HighBooks/CurrentBooks si endless)

  Pausa: PauseOrCancel + !gameOver → timeScale 0 + pauseMenu
  Reanudar: misma tecla / N.  Salir: Y → MainMenu
```

Nota: mientras `learningActive == true`, `timeScale` se fuerza a `0` y se ignora input de pausa/items.

---

## 3. Máquina de estados de Baldi

```
 START: timeToMove = 3; Wander()

 Update():
   timeToMove > 0 ? timeToMove -= dt : Move()
   coolDown -= dt
   baldiTempAnger = max(0, baldiTempAnger - 0.02*dt)
   antiHearingTime -= dt → si <= 0, antiHearing = false
   si endless: cada angerFrequency(1s) → GetAngry(angerRate); angerRate += 0.00025

 FixedUpdate():
   moveFrames > 0 ? moveFrames -= 1; agent.speed = 75 : agent.speed = 0
   raycast desde (pos + up*2), layerMask 769, ignora triggers
   → si impacta tag "Player": db = true; TargetPlayer()
   → si no: db = false

 Wander():  wanderer.GetNewTarget(); agent.SetDestination(wanderTarget)
            coolDown = 1; currentPriority = 0
 TargetPlayer(): agent.SetDestination(player); coolDown = 1; currentPriority = 0

 Move():    si position == previous && coolDown < 0 → Wander()
            moveFrames = 10            // 10 FixedUpdate ≈ 0.2 s
            timeToMove = baldiWait - baldiTempAnger
            previous = position
            slap SFX + animator trigger "slap"

 Hear(pos, priority):
            si !antiHearing && priority >= currentPriority:
              agent.SetDestination(pos); currentPriority = priority

 GetAngry(v):   baldiAnger = max(0.5, baldiAnger + v); recalcular baldiWait
 GetTempAngry(v): baldiTempAnger += v
 ActivateAntiHearing(t): Wander(); antiHearing = true; antiHearingTime = t
```

** layerMask 769 = 0x301 = layers 0 (Default) + 8 + 9.** Hay que replicar esta máscara en el raycast de visión (tanto de Baldi como del Principal).

### Tabla de eventos de sonido (prioridad de `Hear`)

| Evento | Prioridad | Origen |
|---|---:|---|
| Puerta normal / puerta batiente | `1` | `DoorScript`, `SwingingDoorScript` |
| Grabadora de cinta (TapePlayerRecordings) | `4` | `TapePlayerRecordingsScript` |
| Responder muy mal en mate (story, ≥3 fallos) | `7` | `MathGameScript:235` |
| Detención del Principal | `8` | `PrincipalScript:135` |
| Alarm Clock | `8` | `AlarmClockScript:32` |
| Cerca de una salida | `8` | `NearExitTriggerScript:11` |

Regla: `priority >= currentPriority` gana. `currentPriority` se resetea a 0 en cada `Wander()` / `TargetPlayer()`. Anti-hearing tape bloquea todo `Hear` durante 30 s.

### Culpa (`player.guilt`), leída por el Principal

| `guiltType` | Duración | Disparador |
|---|---:|---|
| `running` | 0.1 s | correr con velocidad > 0.1 |
| `faculty` | 1 s | `FacultyTriggerScript` |
| `drink` | 1 s | usar BSODA |
| `escape` | `door.lockTime` (dinámico) | salir del Office Trigger |

El Principal detecta al jugador con raycast (misma máscara 769) solo si `guilt > 0` y no está en su oficina enfadado.

---

## 4. Mapa de estados del Player

```
 Update():
   y = height (fijo)                      // sin salto, movimiento en plano XZ
   MouseMove()   → rotación Y += MouseX * mouseSensitivity * timeScale * flipaturn
   PlayerMove()  → forward/back + strafe, normalizado * speed * dt * sensitivity
   StaminaCheck()
   GuiltCheck()

 moving && Run && stamina > 0 → speed = 16, drena 10/s, guilt("running", 0.1)
 parado → speed = 10, regenera 10/s
 stamina <= 0 → speed = 10

 Estados de "movimiento forzado" (excluyentes):
   sweeping  → move = gotaSweep.velocity*dt + move*0.3     (1 s de failsafe)
   hugging   → move = firstPrize.velocity*1.2*dt + vector hacia delante*3
   jumpRope  → move = 0                                   (se cancela si se mueve ≥1u)
   bootsActive → inmunidad a sweeping/hugging, 15 s

 OnTriggerEnter:
   "Baldi"    → gameOver = true (si !debugMode)
   "Playtime" → ActivateJumpRope() si playCool <= 0
 OnTriggerStay:
   "Gotta Sweep" → sweeping = true, failsave = 1
   "1st Prize"   → hugging = true si velocity > 5, failsave = 1
 OnTriggerExit:
   "Office Trigger" → guilt("escape", door.lockTime)
```

---

## 5. Decisiones pendientes para el port C++

1. **NavMesh → A***: el mapa es una rejilla de habitaciones. Hay que exportar los waypoints de `AILocationSelectorScript` + los límites de `School.unity`. Sustituir `agent.SetDestination` por ruta A*.
2. **Raycasts de visión**: implementar intersección de rayo con los AABB de los muros (máscara 769). Sin esto Baldi "ve" a través de paredes.
3. **timeScale**: `learningActive` y pausa congelan el mundo. En C++ conviene un `float timeScale` global que multiplique todos los `dt` — ojo con el buzz de game over, que usa `unscaledDeltaTime`.
4. **Coroutines**: `BootAnimation`, `Teleporter`, `KeepTheHudOff`, `BootTimer` → convertir a pequeñas máquinas de estados con temporizadores (no hilos).
5. **Audio**: todos los clips son `.wav`. Sincronizar los loops de `ExitReached()` (MachineQuiet → MachineStart → MachineRev → MachineLoop) con un pequeño gestor de canales NDSP.
6. **TextMeshPro**: reemplazar por `bcfnt` + citro2d. Los textos de mate son generados, no assets.
7. **Constantes numéricas**: meterlas en un `constants.h` con los valores de esta tabla. No hardcodear dentro de las funciones.
