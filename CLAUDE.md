# Instrucciones para Claude

## Regla principal

**Siempre pregunta antes de proceder.** Antes de editar archivos, hacer commits, hacer push, abrir PRs o modificar la config del usuario, explica lo que piensas hacer y espera su confirmación explícita. Revisar y analizar está permitido sin preguntar.

- **Antes de programar, primero acordamos un listado de cambios.** Presenta la lista de lo que se va a hacer, espera a que el usuario la apruebe y recién entonces programa. No adelantes código ni cambios de config fuera de lo aprobado.
- Responde en español.
- Opciones nuevas: siempre con switch y apagadas por defecto. Excepciones pedidas por el usuario, siempre encendidas: `Auto whip`, `Emergency heal` y `Auto short circuit`. El Triggerbot va siempre apagado por defecto.
- Nunca modifiques el archivo de config original del usuario: entrega la versión corregida en un archivo nuevo.
- Avanzamos clase por clase en la config; no adelantes cambios de otras clases.

## Proyecto

- Amalgam es un proyecto C++ de Visual Studio (`Amalgam.sln`, MSVC, Windows). No se puede compilar en Linux; el workflow `.github/workflows/msbuild.yml` compila en Windows si GitHub Actions está activado en el repo.
- Las variables del menú se definen en `Amalgam/src/SDK/Vars.h` y se guardan solas en la config; el menú está en `Amalgam/src/Features/ImGui/Menu/Menu.cpp`.
- Orden de objetivos del aimbot: `Amalgam/src/Features/Aimbot/AimbotGlobal/AimbotGlobal.cpp` (`SortTargetsPre` / `SortTargetsPost`).
- Hitboxes de proyectiles (Huntsman, etc.): `GetHitboxPriority` en `Amalgam/src/Features/Aimbot/AimbotProjectile/AimbotProjectile.cpp`.
- Crit hack: `Amalgam/src/Features/CritHack/CritHack.cpp` (`GetCritRequest`).
- Etiquetas de jugadores (Cheater, etc.): se guardan en `Players.json`, no en la config; ver `Amalgam/src/Features/Players/`.

## Config y binds

- Los binds forman un árbol (`Parent` = índice del bind padre, `-1` = raíz). El índice es la posición en el JSON, no la clave.
- Cuando dos binds activos cambian la misma variable, gana el bind hijo; entre hermanos gana el que aparece primero.
- En `Vars`, la clave `-1` es el valor global y las demás claves son el índice del bind que lo cambia.
- Tipos de bind: 0 Tecla (Info: 0 Hold, 1 Toggle, 2 DoubleClick), 1 Clase (Info: 0 Scout, 1 Soldier, 2 Pyro, 3 Demoman, 4 Heavy, 5 Engineer, 6 Medic, 7 Sniper, 8 Spy), 2 Tipo de arma (Info: 0 Hitscan, 1 Projectile, 2 Melee, 3 Throwable), 3 Slot, 4 Misc.
- Double donk (Loose Cannon): golpe directo de la bala + explosión de la misma bala menos de 0,5 s después = explosión con minicrítico. El modificador `Charge weapon` (Projectile → Modifiers) ya lo hace: retiene la mecha para que explote justo al llegar. Para que funcione, el golpe tiene que ser directo (`Splash prediction` en Off).
- El auto airblast y el auto detonate funcionan aunque no se mantenga la tecla del aimbot.

## Progreso (config del usuario y funciones nuevas)

### Compilación
- El usuario compila en su PC con Visual Studio 2026 Community: clonó el repo en su carpeta `source\repos\Claudiosilvag\Amalgam`, redestinó la solución a v145 en local (ese cambio de `Amalgam.vcxproj` no se sube) y compila Release x64. La DLL queda en `output\x64\Release\Amalgamx64Release.dll`.
- GitHub Actions ya está activo: cada push o PR compila la DLL y la deja en Actions → Artifacts.
- La config del juego vive en `...\Team Fortress 2\Amalgam\`.

### Hecho
El historial completo (qué hace cada opción, dónde está su código, lotes por fecha, configs v3 a v20 y notas de firmas) está en `docs/historial.md`. **No se carga solo: léelo únicamente cuando haga falta.**

Índice rápido de lo que ya existe (todo con switch y apagado por defecto, salvo las excepciones de la regla principal):
- Aimbot: Prioritize medic, Prioritize buildings, Triggerbot, Auto melee, Auto dash (+ Dash to back, Warp backstab), Auto whip, Keep healing, Keep disguise, Auto dead ringer, Auto disguise.
- Proyectiles: Body fallback (Huntsman), Autodet delay, Min stickies, Lethal single sticky, Flares through grates, Pipe splash (primarias del Demoman), Loch-n-Load con splash solo en el aire, Detonator con radio 110.
- Curación y Engineer: Emergency heal, Auto arrow team, Extinguish throw/team, Auto uber, Auto short circuit, Wrangler (cohetes anticipados, rango 8192).
- HvH: Auto fakelag (+ Release ticks, Sniper margin, indicador), Crit rage targets.
- Visuals y registro: Sniper sightlines, Spy alert, Sniper alert, Uber alert, registro Automation, avisos de depuración `Proyectil` y `Arma`.
- Misc: Auto rage.

### Notas operativas
- **Configs**: la última entregada es la **v20** (13 dic), hecha sobre la config que el usuario mandó el 11 dic. Las próximas parten de la **última config que mande el usuario**. Mi copia está en el scratchpad (`usuario-11dic.json`), que **se borra si el contenedor se reinicia: pedirla**. Una config vieja avisa "<var> not found" con las opciones nuevas y usa el valor por defecto; se arregla entregando una versión nueva que las incluya.
- **Estado de la config del usuario**: Auto dash apagado en global (sin excepción del Medic); Max targets 3 en global y 6 en el bind `Hitscan`; Auto rage y Crit rage targets apagados; bind 27 `Thirdperson` (tecla + del numpad, toggle); `Recharge limit` 12 con `Release ticks`.
- **Actualización de TF2 que rompe la DLL** (ventana "Failed to load" con una lista de firmas): (1) mirar `rei-2/Amalgam` (`add_repo`, clonar y `git log` buscando "fix for latest game update"); (2) sacar **solo** los cambios de firmas y offsets como parche, nunca una fusión completa; (3) conservar nuestras `CTFClientScoreBoardDialog_OnCommand` y `KeyValues_Initialize` (la de upstream para `KeyValues_Initialize` apunta a `SetName` y no inicializa el objeto: no usarla); (4) si upstream aún no lo arregló, pedir al usuario `bin\x64\engine.dll` y `tf\bin\x64\client.dll` (x64) y buscarlas a mano.
- **Offsets fijos que se mueven sin romper firmas** (la DLL carga pero una opción no hace nada): `Extend queue` (`rcx + 648`), los offsets de `CTFPlayerPanel_GetTeam` y la estructura `CTFWeaponInfo` (rango, daño y cadencia de las armas). Para esta última sirve el aviso `Arma` del registro Automation: si muestra números sin sentido en todas las armas, hay que recalcular los offsets con el `client.dll` del usuario.

### Ideas para el próximo lote (juntar y programar todo de una vez)
- **Wrangler: varios puntos de mira** (7 dic, aprobado para más adelante): con el Wrangler el aimbot prueba un solo punto por objetivo (`GetHitboxPoints` devuelve uno para `TF_WEAPON_LASER_POINTER`) y hace una sola comprobación de visión desde la sentry al centro del cuerpo (`GetHitboxes`), así que descarta enemigos a los que la sentry sí le ve la cabeza o los pies. Además el alcance y el resto de las comprobaciones salen de los ojos del jugador, no de la sentry. Idea: varios puntos por objetivo, comprobados desde la sentry, y elegir el objetivo con más puntos alcanzables.
- **Cohetes de la sentry con predicción real** (7 dic): `WranglerRocket` usa una cuenta a mano (ping + distancia/1100) y solo acepta objetivos en el suelo a menos de 3000 u. Son proyectiles (`CTFProjectile_SentryRocket`, 1100 u/s, sin gravedad): se puede usar la simulación con la sentry como origen y aceptar enemigos en el aire buscando una superficie detrás donde posar el láser.
- **Prioritize airborne para Loose Cannon** (1 dic, idea sin programar aún): modificador nuevo que, solo con `TF_WEAPON_CANNON`, da prioridad máxima a enemigos en el aire (`!m_hGroundEntity()`) para seguir golpeándolos mientras vuelan (juggle). No hace falta para el double donk en sí.
- **Pospuestas por el usuario (3 dic, "por ahora")**: Prioritize airborne (arriba), Auto ping range (el Ping reducer elige `cl_cmdrate` para dejar el ping de la tabla en un rango; el servidor lee `cl_cmdrate` como entero, resta 500/cmdrate + ~22 ms y limita a 5–1000, así que con Fake latency > ~520 no llega a rangos bajos; a mano: Fake latency 500 + `cl_cmdrate 1`), y de las propuestas por clase: Auto sap, Auto cloak, timer de stickies, Auto banner, Auto comer sandvich, alerta de sapper, Auto Jarate a Spies, Auto charge swing.

- **Sin aprobar (6 dic)**: Lethal single sticky no cuenta el bonus de daño por carga de la Quickiebomb (a veces espera una sticky de más, pero nunca detona antes de tiempo).

### Descartado por el usuario
- Ignore 1051 en `[AIMBOT]`, quitar Ignore FOV del airblast, limpieza de opciones inútiles, Prioritize feet en Demoman, Hit chance 50% para Huntsman, separar melee de Shift, mover auto detonate solo al Demoman.
- Huntsman: quitar Target dormant y bajar Hit chance (bastó con Max targets 3).
- Auto detonator jump: no por ahora.

### Pendiente
- Probado y funcionando (24 nov 2026, build #13 de `master`, PR #5, #6 y #7): la DLL carga tras la actualización de TF2 y Extend queue vuelve a funcionar. El triggerbot (PR #8) también funciona en el juego (26 nov).
- Falta confirmar en el juego la Detonator, Extinguish team, los lugares prioritarios, Auto rage y la ballesta del Medic con la config v4 (curar compañeros heridos manteniendo Shift).
- Compilado en verde (11 dic 2026): `master` `febf96af` con los PR #19, #20 y #21. DLL: https://nightly.link/Claudiosilvag/Amalgam/workflows/msbuild/master/Amalgamx64Release.zip (usar la config v20).
- Falta probar en el juego: PR #12 (Auto dash, Auto fakelag, Sniper sightlines, Flares through grates), PR #13 (Auto uber, Auto disguise, Min stickies, Dash to back, Safest backstab record, Backstab margin, Warp backstab, indicador de fakelag, airblast a Demoknights/über), PR #14 (Whip team, Auto whip, Emergency heal con Medigun y ballesta, indicadores con fuente nueva, Dash indicator) y PR #15 (Auto short circuit, cohetes anticipados y Locking del Wrangler) y PR #17 (Auto arrow team, Extinguish throw, Spy alert) y PR #18 (Automation log, Sniper alert, Uber alert, Spy alert cloaked, Disguise while cloaked, Keep healing y los arreglos de Auto melee, Wrangler, Short circuit y Warp backstab) y PR #19 (Pipe splash con el Loch-n-Load, aviso Proyectil, Keep disguise, el dash del Spy contra el fakelag, la detección del Sniper por punto láser, Sniper margin y Release ticks) y PR #21 (rango del Wrangler y aviso `Arma`).
- Wrangler y rango: la sentry sin Wrangler no dispara más allá de 1100 u (límite del servidor, no se puede cambiar desde el cliente); con Wrangler el aimbot ya acepta objetivos hasta 8192 u y los cohetes anticipados hasta 3000 u.
- Opcional: activar Visuals → UI → Scoreboard utility para poner o quitar la etiqueta Rage con clic derecho en la tabla de puntajes.
- El usuario va a probar primero a mano las opciones de Trolldier (`Auto rocket jump`, `Retain blastjump`) antes de que las metamos en la config; no tocar la config del Soldier hasta que lo pida.
