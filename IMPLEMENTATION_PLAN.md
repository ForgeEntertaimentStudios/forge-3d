# Plan de Implementación FORGE 3D

## FASE 0: Auditoría y Preparación (COMPLETADA)

### Resumen del Análisis

**1. Arquitectura del Editor Android**
- Editor principal: `editor/editor_node.cpp`
- Main screen con botones: 2D, 3D, Script, Game, AssetLib
- Barra de herramientas: `editor/run/editor_run_bar.cpp`
- Runner/play: `editor/run/game_view_plugin.cpp`

**2. Controles Run/Play/Stop/Debug Identificados**
| Componente | Archivo | Línea | Detalle |
|------------|---------|-------|---------|
| EditorRunBar | `editor/run/editor_run_bar.h` | 74-80 | play_button, pause_button, stop_button |
| EditorRunBar | `editor/run/editor_run_bar.cpp` | 616-625 | Creación botón play |
| EditorRunBar | `editor/run/editor_run_bar.cpp` | 627-637 | Creación botón pause |
| EditorRunBar | `editor/run/editor_run_bar.cpp` | 639-644 | Creación botón stop |
| EditorMainScreen | `editor/editor_main_screen.h` | 49 | Enum `EDITOR_GAME` |
| EditorNode | `editor/editor_node.cpp` | 9088 | project_run_bar (EditorRunBar) |
| GameViewPlugin | `editor/run/game_view_plugin.cpp` | 355 | FEATURE_GAME control |
| GameViewPlugin | `editor/run/game_view_plugin.cpp` | 570, 910, 1184 | Uso is_playing() |

**3. Renderizador Actual**
- RenderingServer: `servers/rendering/rendering_server.h`
- Renderer por defecto: `servers/rendering/rendering_server_default.h/.cpp`
- Vulkan context: `drivers/vulkan/`
- Mobile renderer: `servers/rendering/renderer_rd/forward_mobile/`

**4. Timeline de Animación**
- AnimationTrackEditor: `editor/animation/animation_track_editor.cpp`
- Track types: Position 3D, Rotation 3D, Scale 3D (líneas 154-168)
- Dibujo keyframes: `draw_key()`, `draw_key_link()` (líneas 2592-2615)

**5. Elementos de Branding Godot Identificados**
| Elemento | Archivo | Ubicación |
|----------|---------|-----------|
| Splash.png | `main/splash.png` | Contiene Godot logo |
| App icon | `main/app_icon.png` | 128x128 Godot |
| Iconos editor | `misc/logo/*.png` | logo.png, icon.png |
| Strings "Godot" | `platform/android/java/editor/src/main/res/values/strings.xml` | godot_game_activity_name |
| Package name | `platform/android/java/editor/build.gradle` | namespace com.godotengine |
| Version | `core/version.h` | GODOT_VERSION_* defines |
| Engine name | `core/config/engine.cpp` | "Godot Engine" |
| About dialog | `editor/gui/editor_about.cpp` | Muestra logo Godot |

**6. Riesgos de Compatibilidad**
- **ALTO**: No eliminar funcionalidades internas de SceneTree, MainLoop, Scripting
- **MÉDIO**: Cambiar package ID romperá proyectos existentes
- **BAJO**: Cambiar iconos y textos (puede hacerse sin breaking changes)

---

## FASE 1: Rebranding COMPLETO de FORGE 3D

### 1.1 Splash Screen y Logo oficial

**Archivos a MODIFICAR:**
- `main/splash.png` → Reemplazar con logo FORGE 3D (1024x414, sin texto "Godot Engine")
- `main/app_icon.png` → Reemplazar con icono FORGE 3D (128x128)

**Alternativa (generado en build):**
- El build genera `splash.gen.h` automáticamente desde `main/splash.png`
- El build genera `app_icon.gen.h` automáticamente desde `main/app_icon.png`

**Acción:**
```bash
# Copiar iconos FORGE existentes
cp misc/logo/logo.png main/splash.png   # 512x207, usar como base
cp misc/logo/icon.png main/app_icon.png # 256x256
```

### 1.2 Branding en Código

**core/version.h** - Añadir defines FORGE3D
```c
#define FORGE3D_VERSION_NAME "Forge 3D"
#define FORGE3D_VERSION_MAJOR 0
#define FORGE3D_VERSION_MINOR 1
#define FORGE3D_VERSION_PATCH 0
```

**core/config/engine.cpp** (línea 155)
```c
dict["name"] = "Forge 3D";
```

**main/main.cpp** (líneas 441-449)
- Usar FORGE3D_VERSION_NAME en lugar de GODOT_VERSION_NAME para output de consola

### 1.3 Android Package ID y Branding

**platform/android/java/editor/build.gradle**
```gradle
namespace "com.forge3d.editor"  # Ya existe según workflow
```

**platform/android/java/editor/src/main/AndroidManifest.xml** (línea 48)
```xml
android:label="Forge 3D"
```

**platform/android/java/editor/src/main/res/values/strings.xml**
```xml
<string name="godot_game_activity_name">Forge 3D Viewer</string>
```

### 1.4 Iconos del Launcher (5 DPIs)

Reemplazar en `platform/android/java/editor/src/main/res/mipmap-*/ic_launcher.png`:
- mipmap-mdpi: 48x48
- mipmap-hdpi: 72x72
- mipmap-xhdpi: 96x96
- mipmap-xxhdpi: 144x144
- mipmap-xxxhdpi: 192x192

Usar icono de `misc/logo/icon.png` como base (256x256).

---

## FASE 2: Eliminar UI de Videojuegos

### 2.1 Ocultar EditorRunBar (Play/Pause/Stop)

**editor/run/editor_run_bar.cpp** - Comentar creación botones (líneas 616-683):
```cpp
// play_button = memnew(Button);
// main_hbox->add_child(play_button);
// ... (omitir creación de todos los botones run)
```

**alternativa:** Establecer `visible = false` en NOTIFICATION_READY

### 2.2 Eliminar menú "Game" del main screen

**editor/editor_main_screen.h** (línea 49)
```cpp
enum EditorTable {
    EDITOR_2D = 0,
    EDITOR_3D,
    EDITOR_SCRIPT,
    // EDITOR_GAME,  // REMOVIDO
    EDITOR_ASSETLIB,
};
```

**editor/editor_node.cpp** - Comentar referencias a EDITOR_GAME

### 2.3 MantENER funcionalidades internas

NO tocar (son necesarios para animación/export):
- `SceneTree`, `MainLoop`, `RenderingServer`
- `editor_run.cpp` (API pública)
- `game_view_plugin.cpp` (solo ocultar UI)

---

## FASE 3: Timeline Profesional

### 3.1 Estructura de Tracks

Modificar `_update_tracks()` en `editor/animation/animation_track_editor.cpp`:

**Antes (actual):**
- Cada Track = fila independiente
- Position, Rotation, Scale en filas separadas

**Después (Forge 3D):**
- Cada NODO = fila principal
- Position/Rot/Scale = canales expandibles bajo el nodo

### 3.2 Implementación técnica

1. Crear estructura de agrupación:
```cpp
struct TrackGroup {
    String node_name;
    Vector<int> track_indices; // Position, Rotation, Scale
    bool expanded = false;
};
```

2. Modificar `_update_tracks()` para agrupar tracks por nodo

3. Añadir botones expandir/contraer

4. Keyframers como diamantes (ya existente)

### 3.3 UI Táctil

- Touch drag = desplazamiento horizontal
- Pinch zoom = ampliación timeline
- Double tap = seleccionar keyframe
- Long press = insertar keyframe

---

## FASE 4: Spike R0 - Integración Filament

### 4.1 Investigación Previa

**Requisitos Filament Android:**
- Filament v1.26.0 (compatible Vulkan 1.0+)
- AAR precompilado: `com.google.android.filament:filament-android:1.26.0`
- ABI: arm64-v8a, x86_64

**Pasos de integración:**

1. **Obtener Filament AAR**
```gradle
implementation 'com.google.android.filament:filament-android:1.26.0'
```

2. **Crear módulo C++ para JNI**
- `modules/filament/` (nuevo directorio)
- `modules/filament/SCsub` (build SCons)

3. **Crear clases JNI**
```cpp
class FilamentRenderer {
    filament::Engine* engine;
    filament::Renderer* renderer;
    filament::Scene* scene;
    filament::View* view;
};
```

4. **Compartir textura entre Vulkan**
- Usar `AHardwareBuffer` + `VK_EXT_external_memory_android_hardware_buffer`
- Importar imagen de Filament al contexto de Godot

### 4.2 Arquitectura Propuesta

```
Godot Editor (UI)
├── Viewport 3D (Control)
│   └── TextureRect con textura Filament
├── Timeline (AnimationTrackEditor)
├── Inspector
└── Filesystem Dock
```

**Render Loop:**
1. Godot exporta escena a glTF en memoria
2. Filament carga glTF
3. Filament renderiza a AHardwareBuffer
4. Godot importa AHardwareBuffer como texture RD
5. Texture muestra preview PBR

---

## FASE 5: Documentación bgfx

### 5.1 Archivo: docs/Bgfx_Integration.md

Documentar:
- Compatibilidad Vulkan/Metal/DirectX
- API C++ bgfx
- Comparación de rendimiento
- Ventajas: menos dependencias, más flexible
- Desventajas: menos documentación, más trabajo de integración

---

## FASE 6: Licenciamiento FORGE 3D

### 6.1 Archivos a CREAR

**LICENSE-FORGE3D.txt** (código original)
```
© 2026 FORGE Entertainment Studios. All rights reserved.

Unauthorized copying, modification, redistribution, or distribution
of proprietary code is prohibited without explicit written permission.
```

**THIRD_PARTY_LICENSES.txt**
- Incluir todos los avisos de terceros
- Godot MIT License
- Filament Apache 2.0
- Todas las dependencias de `thirdparty/`

### 6.2 Código nuevo

Todos los archivos creados por FORGE 3D deben incluir:
```c++
/*
 * FORGE 3D by FORGE Entertainment Studios
 * © 2026 FORGE Entertainment Studios. All rights reserved.
 *
 * This file is part of the proprietary FORGE 3D editor.
 * Unauthorized redistribution or modification is prohibited.
 */
```

---

## PRUEBAS POR FASE

| Fase | Prueba | Herramienta |
|------|--------|-------------|
| 1 | APK arranca con logo FORGE 3D | ADB install |
| 2 | No aparecen botones Run/Play/Stop | Interfaz Android |
| 3 | Timeline funcional con grupos | Animation Player test |
| 4 | Render preview Filament funciona | Modelo de prueba PBR |
| 6 | Licencias correctas en About | Help → About |

---

## LISTA DE ARCHIVOS A MODIFICAR

### FASE 1 (Rebranding):
1. `main/splash.png` - Reemplazar logo
2. `main/app_icon.png` - Reemplazar icono
3. `core/version.h` - Añadir FORGE3D_VERSION
4. `core/config/engine.cpp` - Cambiar nombre a "Forge 3D"
5. `platform/android/java/editor/build.gradle` - Verificar namespace
6. `platform/android/java/editor/src/main/AndroidManifest.xml` - Cambiar label
7. `platform/android/java/editor/src/main/res/values/strings.xml` - Cambiar strings
8. `platform/android/java/editor/src/main/res/mipmap-*/ic_launcher.png` - Reemplazar iconos

### FASE 2 (UI Game Removal):
1. `editor/run/editor_run_bar.cpp` - Ocultar/eliminar botones
2. `editor/editor_main_screen.h` - Eliminar EDITOR_GAME del enum
3. `editor/editor_node.cpp` - Comentar código relacionado

### FASE 3 (Timeline):
1. `editor/animation/animation_track_editor.cpp` - Nueva estructura de tracks

### FASE 4 (Filament):
1. `modules/filament/` - Nuevo directorio
2. `android/build.gradle` - Añadir dependencia Filament

### FASE 6 (Licensing):
1. `LICENSE-FORGE3D.txt` - Nuevo archivo
2. `THIRD_PARTY_LICENSES.txt` - Nuevo archivo

---

## ROLLBACK STRATEGY

Antes de cada fase, crear backup:
```bash
# Backup antes de modificar
cp -r editor/run/editor_run_bar.cpp editor/run/editor_run_bar.cpp.pre-phase2
```

Usar git para versionar cambios:
```bash
git commit -am "PHASE 1: Rebranding completo FORGE 3D"
```
