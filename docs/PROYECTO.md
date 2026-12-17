# Amalgam (fork «Amalgam 666») — documentación completa del proyecto

Documento pensado para que otra IA o una persona nueva entienda **todo el proyecto** sin contexto previo: qué es, cómo se construye, cómo está organizado el código, cómo fluye una ejecución, cómo funcionan la configuración y los binds, qué módulos hay, qué se ha añadido en este fork, qué reglas de trabajo se siguen y cómo revisar un cambio.

Complementa (no sustituye) a:
- `CLAUDE.md`: reglas de trabajo, estado actual y pendientes del fork.
- `docs/historial.md`: historial detallado por lotes de lo añadido al fork (qué hace cada opción y dónde está su código).
- `docs/proyectiles.md`: tabla de física de proyectiles por arma (velocidad, gravedad, hull, mecha).

> Última actualización: 17 dic 2026. Cifras de líneas y de variables son aproximadas y pueden cambiar.

---

## 1. Qué es

**Amalgam** es un cheat (aimbot y utilidades) para **Team Fortress 2** de 64 bits. Se compila como una **DLL** que se inyecta en el proceso `tf_win64.exe`, se engancha (hooks) a funciones del juego y dibuja un menú propio con Dear ImGui. Upstream: `rei-2/Amalgam`. Este repositorio, `Claudiosilvag/Amalgam`, es un **fork personal** de un único usuario, que lo usa en su PC y recibe cambios a medida.

- Lenguaje: **C++** (MSVC, estándar moderno: `std::format`, `std::optional`, structured bindings…), solo **Windows x64**.
- Tamaño: ~118 000 líneas en `Amalgam/src` (de ellas ~26 600 son ImGui/menú/fuentes incluidas).
- Dependencias: **boost 1.87** (NuGet, `packages.config`; se usa `boost::property_tree` para JSON), **Dear ImGui**, **MinHook**, **FreeType** (opcional) — estas tres están en `Amalgam/include/`.
- Licencia: ver `LICENSE.md`.

### 1.1 Aviso de uso
Es software para hacer trampa en un juego online. Aquí se trata solo como código a mantener; no se debe extender para evadir detección de forma maliciosa. Todo el trabajo del fork es opciones de comodidad/automatización pedidas por el usuario.

---

## 2. Construcción (build) y entrega

| Tema | Detalle |
|---|---|
| Solución | `Amalgam.sln`, proyecto `Amalgam/Amalgam.vcxproj` (+ `.filters`, `cpp.hint`) |
| Compilador | MSVC. El usuario compila en local con **Visual Studio 2026 Community**, redestinando a **v145** (ese cambio de `.vcxproj` es local y **no se sube**) |
| Configuraciones | `Release`, `ReleaseAVX2`, `ReleaseFreetype`, `ReleaseFreetypeAVX2` (x64) |
| Salida | `output/x64/<Config>/Amalgamx64<Config>.dll` (+ `.pdb`) |
| CI | `.github/workflows/msbuild.yml`: en cada `push`, `pull_request` y `workflow_dispatch` compila las 4 configuraciones en `windows-latest` y sube los `.dll`/`.pdb` como artefactos |
| Descarga rápida | nightly.link: `https://nightly.link/Claudiosilvag/Amalgam/workflows/msbuild/master/Amalgamx64Release.zip` (la build de `master`) |

**No se puede compilar en Linux.** Los cambios hechos desde un entorno Linux (como una sesión de Claude Code en la nube) se verifican solo leyendo el código y con la compilación de GitHub Actions; la verificación funcional es probando la DLL en el juego.

Carga: la DLL se inyecta (con el inyector que use el usuario) en `tf_win64.exe`. F11 la descarga (`CCore::Loop`).

---

## 3. Mapa del repositorio

```
Amalgam/                      raíz del repo
├─ Amalgam.sln
├─ CLAUDE.md                  reglas de trabajo + estado + pendientes (leer primero)
├─ README.md                  bilingüe ES/EN: novedades y funciones
├─ docs/                      historial.md, proyectiles.md, PROYECTO.md (este)
├─ .github/workflows/msbuild.yml
└─ Amalgam/                   proyecto de Visual Studio
   ├─ Amalgam.vcxproj, packages.config, cpp.hint
   ├─ include/                ImGui, MinHook, freetype (código de terceros incluido)
   └─ src/
      ├─ Core/                CCore: carga, bucle, descarga
      ├─ Hooks/               ~110 archivos, uno por función enganchada (MAKE_HOOK)
      ├─ BytePatches/         parches de bytes en memoria del juego
      ├─ SDK/                 definiciones del juego, Vars.h, globals, eventos, helpers
      ├─ Utils/               hooks, firmas, interfaces, netvars, memoria, matemáticas, teclas…
      └─ Features/            toda la funcionalidad (ver §6)
```

### 3.1 `src/SDK`
- `SDK.h/.cpp`: funciones de ayuda globales (`SDK::Trace`, `SDK::VisPos`, `SDK::VisPosWorld`, `SDK::IsAttacking`, `SDK::AttribHookValue`, `SDK::Output`, `SDK::FriendlyFire`, `SDK::WalkTo`, `SDK::FixMovement`…).
- `Globals.h`: espacio `G::` con estado global entre módulos (`G::Attacking`, `G::CanPrimaryAttack`, `G::AimTarget`, `G::AimPoint`, `G::SilentAngles`, `G::PSilentAngles`, `G::CurrentUserCmd`, `G::OriginalCmd`, `G::Choking`, `G::PrimaryWeaponType`…).
- `Vars.h`: **todas las opciones del menú** (§5).
- `Definitions/`: reimplementación de las clases y estructuras del juego (`CTFPlayer`, `CTFWeaponBase`, `CBaseEntity`, `CUserCmd`, `CGameTrace`, enums como `TF_WEAPON_*`, `TF_COND_*`…). Muchos accesores leen netvars (`m_iHealth()`, `m_vecOrigin()`…) o llaman a funciones del juego por **firma**.
- `Events/`: escucha de eventos del juego (muertes, daño, etc.) para funciones como Auto rage o el resolver.
- `Helpers/`: `ConVars`, `Draw`, `Entities` (`H::Entities`, caché de entidades por grupos: `EntityEnum::PlayerEnemy`, `BuildingTeam`, `WorldProjectile`…), `Fonts`, `Particles`, `TraceFilters`.

### 3.2 `src/Utils`
- `Hooks/`: wrapper de MinHook y macros `MAKE_HOOK`, `CALL_ORIGINAL`, `DEBUG_RETURN`.
- `Signatures/`: `MAKE_SIGNATURE(nombre, dll, patrón, offset)` crea un `S::nombre` que se resuelve al cargar buscando el patrón de bytes (con comodines `?`) en `client.dll`/`engine.dll`/etc. Si una firma no se encuentra, se acumula en el mensaje «Failed to load» y la DLL no carga.
- `Interfaces/` (`I::`): punteros a interfaces del juego (`I::EngineClient`, `I::ClientState`, `I::GlobalVars`, `I::Input`, `I::Prediction`…).
- `NetVars/`, `Memory/`, `Math/`, `KeyHandler/`, `Timer/`, `Hash/` (FNV1A), `ExceptionHandler/`, `Macros/` (`ADD_FEATURE`).

### 3.3 Convenciones de nombres
- Prefijos húngaros: `m_` miembro, `v` vector/`Vec3` o contenedor, `i` entero, `fl` float, `b` bool, `p` puntero, `t` struct, `s` string, `d` double, `m` mapa (`m_mWranglerPoints`).
- Clases `C…`; instancias de features: `ADD_FEATURE(CAimbotHitscan, AimbotHitscan)` crea la global `F::AimbotHitscan`. Utilidades: `U::`, helpers: `H::`, interfaces: `I::`, firmas: `S::`, globals: `G::`, opciones: `Vars::…`.
- Comentarios en inglés dentro del código (los del fork mantienen ese estilo); mensajes al usuario del fork en español.

---

## 4. Ciclo de vida y flujo de ejecución

### 4.1 Carga (`CCore::Load`, `Core/Core.cpp`)
1. Comprueba que el proceso es `tf_win64.exe`.
2. Espera (hasta 60 s) a que el juego esté listo (firma de `client.dll` + ventana de TF2). F11 cancela.
3. `U::Signatures.Initialize()`, `U::Interfaces.Initialize()`, comprobación de `mat_dxlevel`.
4. `U::Hooks.Initialize()`, `U::BytePatches.Initialize()`, `H::Events.Initialize()`.
5. Carga materiales, fuentes y la config actual (`F::Configs.LoadConfig`).
Si algo falla, `LogFailText` escribe `fail_log.txt` y muestra la ventana «Failed to load» con la lista de firmas o hooks rotos.

### 4.2 El hook central: `CHLClient_CreateMove` (`Hooks/CHLClient_CreateMove.cpp`)
Cada tick de entrada del jugador el juego construye un `CUserCmd` (botones, ángulos, movimiento). Amalgam lo intercepta **después** de la función original y lo modifica en este orden:

```
UpdateInfo        → G::Attacking, G::CanPrimaryAttack, tipo de arma…
Spectate, Backtrack.CreateMove, Misc.RunPre
Ticks.Start
  Aimbot.Run                  ← aimbot, auto-funciones (§6.1)
Ticks.End
CritHack.Run, NoSpread.Run, Misc.RunPost
PacketManip.Run (fakelag), Ticks.CreateMove (doubletap/warp)
AntiAim.Run, AntiCheatCompatibility.CreateMove
Visuals.CreateMove, Visuals.LocalAnimations
EnginePrediction.End, Resolver.CreateMove, NoSpreadHitscan…
```
`*pSendPacket` controla si el cmd se envía al servidor (fakelag/ticks).

### 4.3 Aimbot en alto nivel (`Features/Aimbot/Aimbot.cpp`)
`CAimbot::Run → RunMain`:
1. Limpia objetivos antiguos, ejecuta `AutoRocketJump`, `AimbotHitscan.TrackSentryRockets`, `AimbotMelee.ManualSwitch` si el usuario cambió de arma.
2. `ShouldRun`: hay arma, `CanAttack`, `mult_dmg` ≠ 0, UI del juego cerrada, sin `weaponselect` pendiente.
3. Funciones automáticas independientes de la tecla de aimbot: `AutoDetonate`, `AutoAirblast` (+ `RunShortCircuit`), `AutoHeal` (+ `RunEmergency`), `AimbotMelee.RunAutoMelee`.
4. `RunAimbot` por tipo de arma: **Hitscan / Projectile / Melee** (y una segunda pasada con el tipo secundario).
5. `RunTriggerbot` (hitscan).

Cada submódulo de aimbot sigue el patrón **GetTargets → ManageTargets → CanHit → disparar/apuntar**:
- `GetTargets`: construye `std::vector<Target_t>` (jugadores, construcciones, stickies, NPC, bombas) filtrando por FOV y `ShouldIgnore`.
- `CAimbotGlobal::ManageTargets` (`AimbotGlobal.cpp`): ordena (`SortTargetsPre` por FOV/distancia/híbrido), reparte «lugares» de `Max targets` (los prioritarios tienen sus propios lugares: etiquetas Rage/Cheater → construcciones → Medic; los compañeros a azotar con el látigo también), `SortTargetsPost` y `ComparePriority`.
- `CanHit(Target_t&, …)`: comprueba visión/alcance/hitbox y rellena `m_vAngleTo`, `m_vPos`, `m_pRecord`; devuelve `0` (no), `1`/`true` (sí, dispara) o `2` (apuntar sin disparar aún).
- El primer objetivo con `CanHit` ≠ 0 se apunta (`Aim(...)`: Plain/Smooth/Silent/Locking/Assistive) y, si `Auto shoot` y `ShouldFire`, se pulsa `IN_ATTACK`.

`Target_t` (`AimbotGlobal.h`): `m_pEntity`, `m_iTargetType` (Player, Sentry, Dispenser, Teleporter, Sticky, NPC, Bomb), `m_vPos`, `m_vAngleTo`, `m_flFOVTo`, `m_flDistTo`, `m_nPriority`, `m_nAimedHitbox`, `m_pRecord` (registro de backtrack), `m_bBacktrack`.

### 4.4 Otros hooks relevantes
Más de cien hooks (todos en `src/Hooks/<Clase>_<Función>.cpp`): `CL_Move` (ticks/doubletap), `CNetChannel_SendDatagram` (fake latency), `CBasePlayer_CalcView`/`OverrideView` (cámara, FOV, tercera persona), `IPanel_PaintTraverse`/`IEngineVGui_Paint`/`Direct3DDevice9` (dibujo y menú ImGui), `DrawModelExecute`/`ForcedMaterialOverride` (chams/glow), `CTFPlayerShared_InCond`/`IsCritBoosted`, `CTFWeaponBase_CalcIsAttackCritical`/`CanFireRandomCriticalShot` (crit hack), `FX_FireBullets`, `CTFPlayer_FireBullet`, `CPrediction_RunSimulation`, `CTFPlayerPanel_GetTeam` (revelar scoreboard), `CMatchInviteNotification_OnTick` (Extend queue)…

---

## 5. Configuración, variables y binds

### 5.1 Variables (`SDK/Vars.h`)
Todas las opciones se declaran con macros:
```cpp
NAMESPACE_BEGIN(Aimbot) NAMESPACE_BEGIN(General, Aimbot)
    CVar(AutoShoot, "Auto shoot", true);
    CVarEnum(AimType, "Aim type", 0, NONE, nullptr, VA_LIST("Off","Plain","Smooth","Silent","Locking","Assistive"), Off, Plain, Smooth, Silent, Locking, Assistive);
```
- `CVar(nombre, título, valor, flags, min, max, paso, formato)` crea `ConfigVar<T>` (`Value`, `Default`, `Map<int,T>`).
- `CVarEnum` añade un enum asociado (`Vars::…::AimTypeEnum::Silent`); con `DROPDOWN_MULTI` los valores son máscaras de bits (`Players = 1<<0`…).
- Flags: `VISUAL` (va a la config visual), `NOSAVE`, `NOBIND` (no se puede cambiar por bind), `DEBUGVAR`; flags de sliders/dropdowns (`SLIDER_CLAMP`, `DROPDOWN_MULTI`…).
- Hay ~395 variables. Se registran solas en `G::Vars`, así que **añadir una opción nueva es solo declararla en `Vars.h` y dibujarla en `Menu.cpp`**; se guarda y carga sola.
- Secciones principales: `Menu`, `Colors`, `Aimbot` (General, Hitscan, Projectile, Melee, DeadRinger, Disguise, ShortCircuit, Triggerbot, Healing), `CritHack`, `Backtrack`, `Doubletap`, `Fakelag`, `AutoPeek`, `Speedhack`, `AntiAim`, `Resolver`, `ESP`, `Visuals` (UI, Thirdperson, Removals, Effects, Viewmodel, World, Beams, Line, Hitbox, Prediction, Simulation, Path, Trajectory…), `Misc` (Movement, Automation, Exploits, Game, Queueing, Sound…), `Logging`, `Debug`.

### 5.2 Configs (`Features/Configs`)
JSON en `...\Team Fortress 2\Amalgam\Configs\<nombre>.json`; las visuales van aparte (`Visuals\`). `LoadConfig` avisa «<var> not found» por cada opción nueva que la config vieja no tiene y usa el valor por defecto. Para quitar los avisos hay que guardar la config desde el menú o entregar una versión nueva que las incluya.

Formato (simplificado): `{ "Binds": { "0": {…}, "1": {…} }, "Vars": { "Aimbot": { "General": { "Aim type": { "-1": 3, "7": 2 } } } } }`. En `Vars`, la clave `-1` es el valor global y las demás claves son el **índice del bind** que cambia ese valor.

### 5.3 Binds (`Features/Binds`)
Un bind es una condición que, cuando está activa, **sustituye los valores de variables** concretas. Forman un **árbol**: `Parent` = índice del bind padre, `-1` = raíz; **el índice es la posición en el JSON, no la clave**.
- Tipos: `0` Tecla (Info: 0 Hold, 1 Toggle, 2 DoubleClick), `1` Clase (Info: 0 Scout, 1 Soldier, 2 Pyro, 3 Demoman, 4 Heavy, 5 Engineer, 6 Medic, 7 Sniper, 8 Spy), `2` Tipo de arma (0 Hitscan, 1 Projectile, 2 Melee, 3 Throwable), `3` Slot, `4` Misc (Spectated, Zoomed, Aiming…).
- Si dos binds activos cambian la misma variable, **gana el hijo**; entre hermanos, **el que aparece primero**.
- `CBinds::SetVars` aplica los valores del bind activo antes de cada tick; el código lee `Vars::…::X.Value` ya resuelto.
- Ejemplo de uso en el fork: bind `Medic (auto)` (clase Medic, raíz, sin tecla) con Auto melee/Auto dash encendidos.

### 5.4 Etiquetas de jugadores (`Features/Players`)
`Players.json` (no la config) guarda etiquetas por jugador (Friend, Cheater, Rage, Ignored…) con prioridad. `PlayerUtils`: `m_vTags`, `TagToIndex`, `GetPriority`. Las etiquetas modifican el orden y el filtrado del aimbot (prioridad) y activan funciones como `Crit rage targets`.

### 5.5 Menú (`Features/ImGui/Menu/Menu.cpp`, `Components.h`)
Menú ImGui con pestañas; cada opción de `Vars` se dibuja con un componente (`FToggle`, `FSlider`, `FDropdown`, `FColorPicker`, …) que enlaza con la variable y respeta los flags. El menú se abre con una tecla configurable.

---

## 6. Módulos de `Features/` (qué hace cada uno)

| Carpeta | Función |
|---|---|
| `Aimbot/` | Ver §6.1 |
| `AntiCheatCompatibility/` | Modo de compatibilidad con anticheats: limita ángulos, desactiva funciones detectables |
| `Backtrack/` | Registros de ticks de cada jugador (`TickRecord`: origen, huesos, tiempo de simulación) para disparar a posiciones pasadas; fake latency/interp; ventana de backtrack |
| `Binds/` | Árbol de binds (§5.3) |
| `CheatDetection/` | Detecta a otros tramposos (bhop, aim snap, spinbot…) y los etiqueta |
| `Commands/` | Comandos de consola propios (`cat_…`) |
| `Configs/` | Guardar/cargar JSON (§5.2) |
| `CritHack/` | Fuerza o evita críticos prediciendo la semilla aleatoria; `GetCritRequest` decide cuándo pedir crítico (p. ej. contra objetivos Rage) |
| `Debug/` | Herramientas de depuración |
| `EnginePrediction/` | Predicción del movimiento del jugador local como lo hace el motor |
| `ImGui/` | Menú, render, notificaciones, fuentes, easings |
| `Misc/` | Movimiento (bhop, strafe, autostrafe, dash del fork), AutoQueue, AutoVote, Automation (anti-AFK, auto F2/F1, auto rage, auto dead ringer, auto disguise…), utilidades del fork |
| `NetworkFix/` | Correcciones de red |
| `NoSpread/` | Eliminación de dispersión de balas/proyectiles (hitscan y proyectil) |
| `Output/` | Registros y avisos: toasts, consola, chat, menú; incluye el registro `Automation` del fork (`COutput::Automation`) |
| `PacketManip/` | `FakeLag` (Plain/Random/Adaptive + Auto fakelag del fork) y `AntiAim` |
| `Players/` | Etiquetas de jugadores (§5.4) |
| `Resolver/` | Corrige el yaw/pitch falsificado de otros jugadores (automático y manual) |
| `Simulation/` | `MovementSimulation` (simula el movimiento de un jugador N ticks adelante) y `ProjectileSimulation` (simula trayectorias de proyectiles por arma) |
| `Spectate/` | Seguir objetivos como espectador |
| `Ticks/` | Doubletap, warp, recarga de ticks, anti-warp, `Warp backstab` del fork |
| `Visuals/` | ESP, chams, glow, flechas fuera de pantalla, lista de espectadores, trayectorias, líneas, hitboxes, cámara, condiciones del jugador, ángulo falso; alertas del fork (Spy/Sniper/Uber) |
| `World/` | Modulación del mundo (skybox, fog, sombras…) |

### 6.1 Aimbot en detalle (`Features/Aimbot/`)
- **`AimbotGlobal`**: `Target_t`, `ManageTargets`, prioridades, FOV (`EntityCenterInFOV`, `PlayerBoneInFOV`), `ShouldIgnore`, `ShouldAimAtAngle`, `IsHitboxValid`, `ShouldMultipoint`.
- **`AimbotHitscan`**: armas de bala (escopetas, SMG, pistolas, minigun, rifles de Sniper, revólveres, Medigun como «hitscan» de curación, Wrangler). Hitboxes con prioridades (cabeza/cuerpo/pelvis/extremidades), multipoint, backtrack, bodyaim si letal, headshot only, tapfire, esperar carga/headshot, auto scope, auto rev, **Triggerbot** (`RunTriggerbot`), **Wrangler** (§7).
- **`AimbotProjectile`**: cohetes, granadas, flechas, bengalas, frascos, cleavers, bolas, etc. Predice al objetivo con `MovementSimulation`, simula el proyectil con `ProjectileSimulation`, prueba puntos de golpe directo y de **splash** (`GetSplashes`, `GetSplashRadius`), parábolas (Lob angles), carga automática, hit chance, prioridad de hitbox (`GetHitboxPriority`, p. ej. Huntsman).
- **`AimbotMelee`**: ataques cuerpo a cuerpo, backstab (reglas de ángulo del servidor), predicción del golpe, Whip team (látigo del Soldier), **Auto melee**, **Auto dash**, **Warp backstab**, Auto whip.
- **`AutoAirblast`**: reflejar proyectiles con el Pyro, apagar compañeros (Extinguish team), airblast a Demoknights/über, **Auto short circuit** del Engineer.
- **`AutoDetonate`**: detonar stickies/flares al alcanzar enemigos (`CheckTargets`, `Min stickies`, `Lethal single sticky`, `Autodet delay`).
- **`AutoHeal`**: Medigun automática, ballesta (auto arrow), reparación del Engineer, **Emergency heal**, auto uber.
- **`AutoRocketJump`**: salto con cohete/«trolldier» (el usuario lo prueba a mano antes de integrarlo en su config).

---

## 7. El Wrangler (último cambio, PR #23)

**Qué es**: el Wrangler (`TF_WEAPON_LASER_POINTER`) permite al Engineer controlar su sentry: la sentry se gira hacia el punto del láser (lo que tocan los ojos del jugador) y dispara **desde sí misma**. Por eso el aimbot necesita razonar con dos orígenes: la **sentry** (visión/alcance del disparo) y los **ojos** (dónde cae el láser).

Antes del PR #23: un solo punto por objetivo, una sola comprobación de visión desde la sentry al centro, alcance/visión medidos desde los ojos, cohetes solo a objetivos en el suelo.

Ahora (`AimbotHitscan.cpp/.h`):
1. **Varios puntos**: `GetWranglerPoints` prueba centro, cabeza (`maxs.z*0.9`) y pies (`mins.z+6`) de jugadores (un punto para construcciones); cada punto se valida desde la sentry (`VisPosWorld`, ≤8192 u).
2. **Colocación del láser**: `GetWranglerDot` busca dónde poner el punto láser para que la recta sentry→láser cruce el punto: directamente en el punto si los ojos lo ven; si no, en la primera superficie visible detrás de él (hasta 1024 u).
3. **Elegir objetivo**: en `Run`, con Wrangler, los objetivos de igual prioridad se reordenan por número de puntos alcanzables (descendente); cache por tick `m_mWranglerPoints`.
4. **Cohetes** (`WranglerRocket`): intercepción en línea recta (1100 u/s, sin gravedad) con `MovementSimulation`; ya no exige suelo: en el suelo apunta al piso bajo los pies; en el aire, al cuerpo con una superficie detrás a ≤100 u; límite 3000 u; recarga 2,85 s detectada con `TrackSentryRockets` (baja de `m_iAmmoRockets`).
5. Con aim type Silent se fuerza Locking (la torreta tarda en girar). El rango del aimbot con Wrangler es 8192 fijo (no lee el script del arma).

Suposiciones sin verificar en el juego: que el láser cae sobre el jugador (o que atravesarlo no cambia la puntería); alturas aproximadas de cabeza/pies; origen del cohete = sentry + 50 z; el tramo de ≤100 u detrás del objetivo aéreo explota dentro del splash.

---

## 8. Lo añadido en este fork (resumen; detalle en `docs/historial.md`)

Todo con switch y **apagado por defecto**, salvo `Auto whip`, `Emergency heal` y `Auto short circuit` (siempre encendidos por petición del usuario); el Triggerbot va siempre apagado.

- **Aimbot general**: Prioritize medic, Prioritize buildings, lugares propios para objetivos prioritarios, Triggerbot, Auto melee (+Switch back, Keep healing, Keep disguise), Auto dead ringer, Auto disguise, Auto dash (+Dash to back, Safest backstab record, Backstab margin, Warp backstab, Dash indicator), Auto whip.
- **Proyectiles**: Body fallback (Huntsman), Autodet delay, Min stickies, Lethal single sticky, Flares through grates, Pipe splash, Loch-n-Load (splash solo en el aire), Detonator radio 110, corrección de `GetDrag`.
- **Curación/Engineer**: Emergency heal (Medigun y ballesta), Auto arrow team, Extinguish throw/team, Auto uber, Auto short circuit, Wrangler (rango 8192, cohetes anticipados, y ahora el PR #23).
- **HvH**: Auto fakelag (+Auto triggers, Auto distance, Sniper margin, Release ticks, indicador), Crit rage targets.
- **Visuals**: Sniper sightlines, Spy alert (+cloaked), Sniper alert, Uber alert, fuente y color de alertas.
- **Misc/Logs**: Auto rage, registro `Automation` (con avisos de depuración `Proyectil` y `Arma`).
- **Firmas**: parches tras las actualizaciones de TF2 de nov y dic 2026.

---

## 9. Reglas de trabajo del fork (de `CLAUDE.md`)

1. **Preguntar antes de proceder**: antes de editar, hacer commit/push, abrir PR o tocar configuración del usuario, explicar lo que se va a hacer y esperar confirmación. Revisar/analizar no necesita permiso.
2. **Primero se acuerda un listado de cambios**, el usuario lo aprueba y recién entonces se programa. No adelantar cambios no aprobados.
3. Responder en **español**.
4. **Opciones nuevas siempre con switch y apagadas** (excepciones arriba).
5. **Nunca modificar la config original del usuario**: se entrega la corregida en un archivo nuevo (versiones `default-nueva-vN.json`; la última entregada es la v20). Las siguientes parten de la **última config que mande el usuario**.
6. Avanzar **clase por clase** en la config.
7. No abrir PR sin que el usuario lo pida. Desarrollar en la rama indicada por la sesión (aquí `claude/gifted-mayer-y74llw`).
8. Nada de modelos/IDs en commits, PR ni comentarios de código.

### 9.1 Actualización de TF2 que rompe la DLL
Síntoma: ventana «Failed to load» con una lista de firmas. Receta: (1) mirar upstream `rei-2/Amalgam` buscando «fix for latest game update»; (2) sacar **solo** los cambios de firmas y offsets como parche, nunca una fusión completa; (3) conservar nuestras `CTFClientScoreBoardDialog_OnCommand` y `KeyValues_Initialize` (la de upstream para esta última apunta a `SetName` y no inicializa: no usarla); (4) si upstream no lo ha arreglado, pedir al usuario `bin\x64\engine.dll` y `tf\bin\x64\client.dll` y buscar las firmas a mano.
Otro tipo de rotura: offsets fijos que se mueven sin romper firmas (la DLL carga pero una opción no hace nada): `Extend queue` (`rcx + 648`), `CTFPlayerPanel_GetTeam`, y la estructura `CTFWeaponInfo` (rango/daño/cadencia; el aviso `Arma` del registro Automation ayuda a detectarlo).

---

## 10. Estado actual y pendientes (17 dic 2026)

- `master` compilado en verde con los PR #19–#21 (DLL en nightly.link, usar config v20).
- **PR #23** (Wrangler: varios puntos, objetivo con más puntos, cohetes al aire): abierto, sin compilar ni probar en el juego.
- Falta probar en el juego: PR #12–#19, #21 (Auto dash, Auto fakelag, Sniper sightlines, Auto uber, Auto disguise, Min stickies, Dash to back, Warp backstab, Whip/Auto whip, Emergency heal, Auto short circuit, Wrangler, Auto arrow team, Extinguish throw, Spy/Sniper/Uber alert, Automation log, Pipe splash, Keep disguise, Sniper margin, Release ticks, rango del Wrangler y aviso `Arma`).
- Ideas para próximos lotes: Prioritize airborne para Loose Cannon; Auto ping range; Auto sap, Auto cloak, timer de stickies, Auto banner, Auto sandvich, alerta de sapper, Auto Jarate a Spies, Auto charge swing (estas últimas pospuestas por el usuario).
- Descartado por el usuario: Ignore 1051 en `[AIMBOT]`, quitar Ignore FOV del airblast, limpieza de opciones, Prioritize feet en Demoman, Hit chance 50 % para Huntsman, separar melee de Shift, mover auto detonate solo al Demoman, Auto detonator jump.
- Sin aprobar: Lethal single sticky no cuenta el bonus de carga de la Quickiebomb.

---

## 11. Cómo revisar un cambio en este proyecto

1. **Leer el diff** (`git diff master...HEAD`) y los comentarios en inglés del código nuevo.
2. **Compilar mentalmente**: tipos de `Vec3`, uso de `std::optional`, referencias a elementos de contenedores, includes (muchos vienen de `SDK.h`).
3. **Comprobar que respeta las reglas** (§9): switch y valor por defecto apagado; sin tocar config; sin cambios fuera de lo acordado.
4. **Verificar los flujos**: ¿afecta a `Run`/`CanHit`/`ManageTargets`? ¿devuelve `0/1/2` coherentes? ¿restaura variables temporales (`Vars::…Value` se modifican a veces de forma temporal con RAII o al final de la función)?
5. **Impacto en rendimiento**: `CreateMove` corre cada tick; cuidado con movement-sim o trazas por objetivo (límite `Max targets`).
6. **Interacciones**: Auto fakelag ↔ Warp backstab ↔ dash ↔ doubletap; Auto melee ↔ cambio manual de arma; Emergency heal ↔ aimbot de Medigun; Silent ↔ Locking del Wrangler.
7. **Pruebas reales**: solo en el juego (no hay tests automáticos). El registro `Automation` y los avisos `Proyectil`/`Arma` sirven de ayuda.

---

## 12. Glosario rápido

- **Hu / u**: unidad de distancia de Source (1 Hu ≈ 1,9 cm; un jugador mide ~82 u).
- **Hitscan**: arma de impacto instantáneo (balas). **Proyectil**: arma que lanza un objeto con velocidad/gravedad.
- **Backtrack**: usar posiciones pasadas de un jugador para disparar compensando la latencia.
- **Splash**: daño de explosión de área; **splash radius**: radio.
- **Fakelag/Choke**: retener paquetes de entrada para que el servidor reciba menos actualizaciones; **doubletap/warp**: acumular y gastar ticks para actuar más rápido.
- **pSilent / Silent / Locking**: modos de apuntado sin mover la cámara del jugador (pSilent solo en el tick del disparo con paquete retenido).
- **Crit hack**: predecir la semilla aleatoria para forzar críticos.
- **Netvar**: variable de entidad replicada por red que el cliente puede leer.
- **Firma (signature)**: patrón de bytes que localiza una función del juego aunque cambie de dirección tras una actualización.
- **Hook**: desvío de una función del juego a una nuestra (MinHook).
- **Bind**: condición (tecla, clase, arma…) que cambia valores de variables mientras está activa.
