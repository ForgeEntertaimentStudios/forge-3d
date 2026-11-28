# Renderer: Filament sobre Vulkan

## Objetivo

Que el viewport 3D de **Forge 3D** use **Google Filament** como renderer en
tiempo real, con backend **Vulkan**, priorizando **Android/mobile** sin perder
la posibilidad de compilar en desktop.

## Punto de partida de Godot 4.7.2

Godot ya tiene dos renderers sobre Vulkan:

- **Forward+**: escritorio, muchas luces, GI, sombras, post-proceso completo.
- **Mobile**: variante optimizada para móviles (el que usaremos como baseline).

La pila es: `RenderingServer` → `RendererSceneRender` → `RenderingDevice` →
Vulkan. Los materiales usan el lenguaje de shaders de Godot y se compilan a
SPIR-V. Sustituir esta pila por completo es un proyecto de muchos meses y
rompería el editor, la UI y el ecosistema de recursos.

## Opciones de integración

### A. Sustitución total del `RenderingServer`

Filament pasa a ser el único renderer de Godot. Implica reimplementar
viewport, sombras, GI, post-proceso, materiales, partículas, GI probes, etc.,
y traducir todos los shaders de Godot a materiales Filament (`.filamat`).

- **Ventaja:** integración limpia a largo plazo.
- **Riesgo:** altísimo; bloquea el resto del producto durante meses.
- **Decisión:** no ahora.

### B. Puente offscreen (recomendado)

Filament renderiza la escena 3D a una **textura offscreen** y Godot la muestra
en un `Control`/`TextureRect` del viewport de animación. Godot sigue siendo el
anfitrión del editor, la timeline, los paneles y la entrada; Filament solo
dibuja el preview 3D.

- **Ventaja:** aísla el riesgo, permite iterar el renderer sin tocar el resto
  del motor, y se puede activar/desactivar por feature flag.
- **Complejidad:** compartir la textura entre dos contextos Vulkan (Filament y
  Godot). En Android la vía correcta es `AHardwareBuffer` + memoria externa
  Vulkan (`VK_EXT_external_memory_android_hardware_buffer`), importada en el
  `RenderingDevice` de Godot. El readback a CPU queda solo como fallback de
  desarrollo.

### C. Puente de escena (complementario a B)

Exportar la escena de Godot a **glTF 2.0** y cargarla en Filament con
`filament::gltfio`. La animación (huesos, morph targets, curvas) viaja en el
glTF; la timeline de Godot sigue siendo la fuente de verdad.

- **Ventaja:** reutiliza el ecosistema glTF de Filament y su PBR.
- **Límite:** no cubre materiales propietarios de Godot ni efectos del editor;
  para eso hace falta un traductor de materiales.

## Decisión

**B + C**: Filament como **motor de render adicional seleccionable**, igual que
Blender ofrece Cycles junto a EEVEE. No reemplaza al renderer de Godot: se elige
en la configuración del proyecto/editor y se puede volver al renderer Mobile en
cualquier momento. Filament se alimenta de una escena glTF/escena nativa
sincronizada desde Godot. El renderer Mobile de Godot queda como opción por
defecto, fallback y renderer del propio editor.

## Desafíos técnicos

1. **Dos instancias Vulkan.** Filament crea su propio `VkInstance`/`VkDevice`.
   No se puede asumir que comparta device con Godot. La textura compartida debe
   usar memoria externa (Android: `AHardwareBuffer`).
2. **Ciclo de vida Android.** `SurfaceView`, pausa/reanudación de la activity,
   pérdida de superficie y rotación. El engine Filament debe recrearse de forma
   controlada.
3. **Drivers móviles.** El backend Vulkan de Filament está soportado, pero
   OpenGL ES es el camino más probado. Hay que probar en Adreno, Mali y
   PowerVR; incluir fallback a OpenGL ES si Vulkan falla.
4. **Materiales.** Godot Shader → Filament material es una traducción no
   trivial (PBR, blend modes, uniforms). Empezar con un subconjunto PBR y
   ampliar.
5. **Sincronización de escena.** Transformaciones, esqueleto, blend shapes y
   cámaras deben copiarse por frame sin bloquear el hilo de render.
6. **Rendimiento.** Evitar readbacks; medir GPU/CPU con `adb shell dumpsys
   gfxinfo` y las herramientas de Filament.

## Hitos

| Hito | Entregable | Criterio de aceptación |
|------|------------|------------------------|
| R0 | Spike nativo Filament en Android | Un glTF animado se ve con Vulkan en el teléfono |
| R1 | Textura compartida Filament → Godot | El preview aparece dentro de un `Control` de Godot sin readback |
| R2 | Sincronía de escena/cámara | Mover la cámara en Godot actualiza el preview de Filament |
| R3 | Animación | Reproducir una animación de huesos desde la timeline de Godot |
| R4 | Feature flag estable | Alternar renderer Godot/Filament sin reiniciar el editor |

## Dependencias y build

- Filament se distribuye con librerías nativas y AARs para Android; en CI se
  descarga una versión fijada (no compilar Filament desde cero al principio).
- Licencia Apache 2.0: conservar `NOTICE` y avisos.
- El APK del editor seguirá compilando con Godot Vulkan hasta que R1 esté
  estable; Filament se añade como dependencia opcional.

## Riesgos

| Riesgo | Mitigación |
|--------|------------|
| Complejidad de memoria externa Vulkan | Empezar con readback en desarrollo, luego AHardwareBuffer |
| Inestabilidad en drivers | Matriz de dispositivos + fallback OpenGL ES |
| Scope creep del renderer | Feature flag y hitos R0–R4 separados del producto |
| Divergencia con upstream Godot | Mantener cambios en `modules/forge3d/` y parches mínimos |
