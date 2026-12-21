# Pizza Delivery PS2 (esqueleto)

Estructura copiada del port de referencia (LucianoDoS/slendytubbies-ps2, MIT):

    ps2/Makefile     compila build/PIZZA.ELF con PS2SDK + gsKit
    ps2/src/         codigo C (por ahora solo ps2_main.c = hola mundo)
    ps2/generated/   (futuro) mundo convertido desde Unity: *.bin + headers
    tools/           lectores de Unity 3.5 y desensamblador IL (Python)
    build_ps2.sh     atajo para compilar

Pasos: 1) compilar y ver el triangulo en PCSX2 (Fast Boot). 2) conversores de assets. 3) menu. 4) casa.

## Compilar con GitHub (sin instalar nada)
1. Subir esta carpeta a un repo (recomendado: **privado**).
2. Pestaña **Actions** -> "Build PIZZA.ELF" se ejecuta sola en cada push.
3. Al terminar: abrir la ejecucion -> **Artifacts** -> `PIZZA-ELF` -> descargar `PIZZA.ELF`.
4. Probar en PCSX2 (Fast Boot) o en PS2 con Free McBoot (`mass:/PIZZA/PIZZA.ELF`).
Si el build falla, copiar el log rojo y pasarlo para corregir.

## Estado (paso 2): cargador de mundo
- `ps2/src/pz_world.[ch]`: lee los `.bin` (formato PZW1), esfera envolvente por lote, dibuja por callback con cribado y presupuesto de triangulos.
- `ps2/tests/host_render.c`: prueba en PC (sin PS2):
  `gcc -O2 -Isrc tests/host_render.c src/pz_world.c -lm -o host_render && ./host_render generated/level1_world.bin out.ppm`
- `ps2/generated/level1_spawn_view.png`: lo que se ve al aparecer el jugador (generado con esa prueba).
- Controles en PS2: stick izq mover, stick der mirar, Arriba/Abajo cambia triangulos por cuadro, Start reinicia.

## Decisiones de alcance
- **Particulas: eliminadas del port** (ParticleEmitter/Animator/Renderer de level1, level2 y level4). No se convierten ni se dibujan.

## Estado (paso 3): triggers y cajas de colision
- `tools/convert_colliders.py <uploads> level1 ps2/generated` -> `levelN_colliders.h` (cajas orientadas, trigger/solido, script asociado).
- `ps2/src/pz_collide.h`: prueba punto-en-caja (C puro).
- `ps2/tests/host_collide.c`: prueba en PC (`gcc -Isrc -Igenerated tests/host_collide.c -o host_collide && ./host_collide`).
- Pendiente: colision de paredes (MeshCollider -> rejilla 2D), SphereCollider/CapsuleCollider, y el controlador del jugador (altura 2.0, radio 0.4, escalon 0.4, pendiente 45 grados).

## Estado (pasos 4 y 5): colision, terreno y caminar
- **Rejilla de colision** `tools/convert_grid.py <uploads> level1 ps2/generated 0.25` con `PZ_CROP="60,125,0,106"` -> `level1_grid.bin` (PZG1, 0.25 m, hasta 3 pisos/celda, ~880 KB). Incluye el terreno como piso, mallas de colision y rampas finas (`StairFlat`). `src/pz_grid.[ch]`: `pz_grid_floor`, `pz_grid_can_stand`, `pz_grid_move` (radio 0.3 m, deslizamiento, pendiente 45 grados).
- **Terreno** `tools/convert_terrain.py` -> `levelN_terrain.bin` (PZT1, 129x129) + baldosas visibles dentro de `levelN_world.bin`. `src/pz_terrain.[ch]`: altura bilineal. level1 = suelo plano; level2/level4 = llano con colinas en el borde (hasta ~50 m).
- **Dibujado**: recorte contra el plano cercano (el suelo ya no desaparece bajo los pies). Vistas: `ps2/generated/level1_vistas_con_suelo.png`.
- **Bloqueos dinamicos** (`upstairBlocker`, `Cube` junto a la puerta, `Blocker*`): cajas solidas en `levelN_colliders.h` con `solid_on[]` en `ps2_main.c`; la historia las enciende/apaga.
- **Triggers**: `pz_find_trigger(..., PZ_TRIGGER_PAD)`; en Unity salta al tocar la capsula (radio 0.4), no el centro.
- `ps2_main.c`: Select alterna caminar/volar; en caminar usa la rejilla y las cajas solidas, e imprime "entro al trigger N (script S)".
- **Pruebas en PC** (`ps2/tests`): `host_collide`, `host_terrain`, `host_grid`, `host_walk`, `host_render`. `host_walk` simula caminar del inicio a cada trigger con camino que respeta el radio.

### Pendiente / conocido
1. **Piso de arriba**: la escalera sube y la mitad oeste se recorre, pero la mitad este (estante, voz de arriba, RoomCollider) no conecta aun. Causa sin determinar (ver `error_piso_arriba.png`).
2. **Texturas**: el cargador pinta color medio por lote; falta subir las texturas CLUT8 a la GS.
3. **Personajes/animaciones, audio, luces, menu, level2/level4 como juego** (level2: falta rejilla de colision).
4. **Rendimiento**: sin zonas ni 30 FPS medidos; presupuesto de triangulos manual (Arriba/Abajo).
5. Todo el codigo de PS2 esta **sin compilar** (solo revisado contra cabeceras de prueba). La logica comun esta probada en PC.

## Estado (paso 6): correcciones tras la primera prueba en PS2 + rendimiento
Reportado en consola real/PCSX2: arranca; objetos se deformaban al moverse; no se podia saltar; FPS bajos en algunas zonas.
- **Deformacion**: la GS solo admite +-2048 px; los triangulos cercanos pasaban de +-26000 px. `pz_draw_world` ahora recorta contra el plano cercano y una banda de guarda (`guard`=2.5x media pantalla). Prueba: `tests/host_clip.c` (antes 21335 vertices fuera de rango, ahora 0). Z de 24 bits (`GS_PSMZ_24`, `zscale`=16777215) en vez de 16.
- **Salto y gravedad**: `src/pz_player.[ch]` (X = saltar, 1.0 m, gravedad 10). Probado en PC con `tests/host_jump.c` (salto 1.08 m, 0.9 s en el aire, sin doble salto, subir/bajar la rampa no cuenta como caida).
- **Rendimiento**:
  1. `tools/convert_scene.py` simplifica por agrupacion de vertices los props chicos con demasiados triangulos (cap = 60 + 400*radio): level1 191.842 -> 61.783 triangulos, 4.8 -> 1.5 MB. `NODECIMATE=1` lo desactiva.
  2. `tests/host_vis.c` calcula que lotes NUNCA se ven desde afuera de la casa (muestreo del exterior, 1360 vistas) y los marca (bit 0 de `pz_batch.pad`). Con la camara fuera de la caja de la casa (`level1_vis.h`) no se dibujan: 47% menos triangulos por vista exterior (80 vistas; 73 identicas, maximo 77 px distintos de 229376).
  3. Cribado por tamano en pantalla (`min_px`).
- **Orden de regeneracion**: `convert_scene.py` -> `convert_terrain.py` -> `convert_colliders.py` -> `convert_grid.py` (con `PZ_CROP`) -> compilar y correr `tests/host_vis.c` (parchea `level1_world.bin` y genera `level1_vis.h`).
- **Controles**: stick izq = mover, stick der = mirar, X = saltar, Select = caminar/volar, Arriba/Abajo = triangulos por cuadro, Start = reiniciar.
- Pruebas en PC: `host_collide`, `host_terrain`, `host_grid`, `host_walk`, `host_clip`, `host_jump`, `host_render`, `host_vis`.
- Observado sin resolver: un poligono lavanda grande aparece en el cielo/costado desde el punto de inicio (objeto del nivel no identificado).

## Estado (paso 7): la historia (logica de juego)
Orden de trabajo acordado: **primero logica e historia; las texturas se agregan cuando este todo el juego.**
- `ps2/src/story.[h,cpp]`: port a **C++ simple** (sin Unity, sin MonoBehaviour/GameObject, sin STL/new/excepciones/RTTI) de `MainScript` y de los scripts de zonas: DoorOpenClose, lobbyTrigger, PlacePizza, roomTrigger, upstairMessage, itsFromUpstairsMessage, cupboardSearch, attendCell, attendPhone, seeEnemy, pizzaPile, loadScene, loadMenu, escape. Mismos nombres de funciones y de banderas que el original; cada funcion lleva un comentario en espanol que explica que hace. Las corrutinas de Unity (`yield WaitForSeconds`) son maquinas de estados con temporizador (`Update(dt)`). Textos de dialogo y esperas = los del juego original (sacados de Assembly-UnityScript.dll).
- `ps2/src/enemy.[h,cpp]`: IA del Lurker (`enemyFollow`: gira con Slerp a rotationSpeed=3 y avanza a moveSpeed=3).
- `ps2/src/story_c.[h,cpp]`: puente C<->C++ y "anfitrion" de la PS2. Efectos reales hoy: bloqueo de la puerta (caja `Cube`) y de la escalera (`upstairBlocker`), subtitulos, cambio de escena (solo anunciado). Objetos/sonidos solo se anuncian por consola (`[historia] ...`).
- `ps2/src/pz_solids.[h,c]`: cajas solidas dinamicas por nombre. `ps2/src/pz_text.[h,c]` + `generated/font_ui.h` (`tools/make_font.py`): subtitulos en pantalla con tipografia de pixeles propia.
- `ps2_main.c`: eventos de entrada Y salida de cada zona; reloj real (`frame_dt`, registro Count del CPU) para que los dialogos duren lo mismo con FPS bajos.
- Linea de tiempo de una partida completa simulada: `docs/linea_de_tiempo_historia.txt`.
- (Los supuestos `block1` = `upstairBlocker` y puerta = `Cube` quedaron CONFIRMADOS en el paso 8 leyendo las referencias serializadas.)
- Pruebas: `host_story.cpp` (62 verificaciones: toda la historia + enemigo), `host_bridge.c`, `host_text.c`.
- **Pendiente**: objetos que la historia enciende (cuerpos, caja de pizza, vela, luces...) -> son GameObjects inactivos que hay que exportar; audio; torbellino de camara; fundido de loadMenu; level2/level3/menu como escenas jugables; piso de arriba de la casa.
- Makefile: regla nueva para `.cpp` (`g++ -fno-exceptions -fno-rtti`). Si GitHub Actions falla en C++, pegar el error.

## Estado (paso 8): los objetos de la historia
- **Referencias reales**: `tools/story_objects.py` + `tools/fieldtypes.py` leen los MonoBehaviour serializados (campos publicos en orden de declaracion, 8 bytes por referencia) y resuelven a que GameObject apunta cada campo (`PlacePizza.corpseOfMia` -> `MiaStuckOnWall`, etc.).
- **Grupos de mallas**: cada objeto de la historia es un grupo (`pad >> 8` en `pz_batch`); `levelN_objects.h` (generado) da el grupo de cada `ObjId`, su estado inicial y su caja. 14 grupos + la puerta en level1. Objetos que lleva el jugador (pizza, vela) se guardan en coordenadas de camara (`PZ_BATCH_VIEWMODEL`).
- **Personajes con huesos** (Mia y el hombre): `tools/skinbake.py` + `tools/animclip.py` los hornean a malla fija con la pose de su clip (`t-pose_5` / `t-pose_6`: la pose del juego ES la T, "pegados a la pared"). Simplificados de ~13.000 a ~1.800 triangulos c/u.
- **Puerta**: la hoja (`door2_dxf1/Mesh1`) gira 60 grados en 2 s alrededor de su pivote con las claves exactas de `DoorOpen`/`DoorClose` (`group_yaw`, `group_pivot`). La caja `Cube` es hija de la hoja: bloquea hasta que gira > 0.7 rad.
- **Luz**: `ELECTRICITY` apagado oscurece la escena (`dim`, `fog_far`). **Cuerpo de Mia**: al agarrar el celular se activa su gravedad y cae 2.07 m hasta el piso (corrige un error previo: `attendCell.rigidBody` es de Mia, no del celular).
- **Errores corregidos del exportador**: (1) ignoraba `MeshRenderer.enabled`: dibujaba 13 cajas invisibles (bloqueos, triggers) y la capsula del jugador (probable origen del poligono lavanda); (2) ignoraba objetos apagados por su PADRE; (3) no leia las primitivas integradas de Unity (`Plane`, `Cube`: tele, poster); (4) dibujaba materiales totalmente transparentes (el `Fader`).
- Pruebas nuevas: `host_objects.c` (15 verificaciones: aparece/desaparece cada objeto, oscuridad, personajes por pixeles visibles, puerta), `host_bridge.c` (19: puerta, escalera, caida de Mia). Imagenes: `docs/objetos_secuencia.png`, `docs/personajes.png`, `docs/puerta.png`.
- Orden de regeneracion de level1: `convert_scene.py` -> `host_vis` (parchea `level1_world.bin`) .
- **Pendiente**: sonidos (siguen solo en consola), texturas, level2/level4 (objetos y logica), torbellino de camara, fundido final, menu, piso de arriba de la casa, medir FPS en consola real.
