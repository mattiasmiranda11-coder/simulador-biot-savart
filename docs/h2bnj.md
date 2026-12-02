# Hito 2 – Parte de Benjamín (M4: interfaz)

**Tareas:** T3.2.1 (panel de control), T3.2.2 (inspector de puntos), T4.2.1 (CMake).
**Requisitos cubiertos:** RF1–RF4, RF7, RF8, RF10, RF11 (ver documento de análisis).

## Estructura (dos capas)
| Capa | Archivos | Depende de Qt |
|---|---|---|
| Lógica | `include/logica/*`, `src/logica/*` | No (se prueba con `test_interfaz`) |
| Interfaz | `include/gui/*`, `src/gui/*`, `src/main.cpp` | Sí (Qt Widgets, Qt 5 y 6) |

- `ParametrosSimulacion`: paquete de datos que el panel entrega (tipo, corriente, dimensiones, plano, límite).
- `ValidadorParametros`: RF10, valida dimensiones y coordenadas.
- `CalculadorCampo`: une geometría (Mattias) y solver (Freddy): campo en un punto, malla del plano y
  comparación con la fórmula analítica de la espira (RF11).
- `ControlPanel`: geometría, corriente, dimensiones, plano, **Calcular** y **Restablecer ejemplo**; avisa
  cuando hay que recalcular (RF4).
- `PointInspectorWidget`: (x, y, z) → Bx, By, Bz y |B| en T; comparación con μ0·I/2R.
- `VentanaPrincipal`: aloja los dos paneles y dos pestañas de visualización:
  - **Canvas 2D**: `CanvasIntegrado` = `CanvasWidget` de Tomás (fondo, ejes, conductor) + su `ArrowRenderer`
    (flechas y leyenda). Su `paintEvent` aún no llama al `ArrowRenderer`; la clase hija lo hace desde fuera.
  - **Vista alternativa**: `CanvasProvisional`, canvas propio con `QPainter` (lógica en `EscenaCampo`, sin Qt).
  - Botón **Exportar imagen (PNG)**: guarda la pestaña visible.

## Cómo se conecta Tomás (canvas)
Sus archivos (`CanvasWidget`, `ArrowRenderer`, `View3DProjection`) van en `src/gui/`, sin modificar.
Mi enum se llama `PlanoSimulacion` para no chocar con su `PlanoObservacion`. `View3DProjection` aún no
se usa en ninguna vista (la 3D no está integrada).

## Geometrías (según el código de Mattias)
Cable recto: sobre el eje X, centrado, corriente hacia +X. Espira: plano XY, antihoraria (B en +z si I > 0).
Bobina: hélice sobre el eje Z, de -L/2 a +L/2. Puntos a menos de 1 mm del conductor se excluyen (solver).

## Compilar
Abrir `CMakeLists.txt` en Qt Creator (Qt 5 o 6). Si no encuentra Qt, compila solo el núcleo y las pruebas.
Requiere que los headers de Freddy estén en `include/fisica/`.
Ejecutables: `bin/biotsavart_app`, `bin/test_fisica`, `bin/test_interfaz`.

## Archivos compartidos modificados
`CMakeLists.txt` (T4.2.1) y `src/main.cpp` (reemplaza el marcador por la ventana real).
