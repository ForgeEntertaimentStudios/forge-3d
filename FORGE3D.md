# Forge 3D by F.E.S

Fork de **Godot Engine 4.7.2-stable** orientado a convertirse en una
**herramienta de animación 3D** (estilo Blender/Maya), conservando todo el
motor original durante las primeras fases.

- **Nombre del proyecto:** Forge 3D by F.E.S
- **Estudio:** Forge Entertaiment Studios (F.E.S)
- **Repositorio:** `ForgeEntertaimentStudios/forge-3d`
- **Base:** Godot 4.7.2-stable
- **Renderer objetivo:** Google Filament sobre Vulkan (mobile)
- **Licencia:** MIT (se conservan los avisos de copyright originales)

## Base legal

- Godot Engine es software libre bajo licencia **MIT**.
- Google Filament es software libre bajo licencia **Apache 2.0**.
- Este fork conserva los avisos de copyright originales de ambos proyectos.
- El nombre "Godot" es una marca registrada de la Godot Foundation: la
  distribución de este fork usará un nombre e identidad propios (**Forge 3D**).

## Estado

| Fase | Objetivo | Estado |
|------|----------|--------|
| M0 | Fork, CI y APK Android compilando | En curso |
| M1 | Rebranding + workspace de animación | Pendiente |
| M2 | Mejoras de animación (timeline, curvas, IK, poses, retargeting) | Pendiente |
| M3 | Render/export de video y presets | Pendiente |
| R0 | Spike de Filament (Vulkan) en Android | Pendiente |
| R1 | Puente de textura Filament → Godot | Pendiente |
| R2 | Sincronizar escena/cámara/animación con Filament | Pendiente |

## Renderer

La estrategia se detalla en [`docs/RENDERER.md`](docs/RENDERER.md). Resumen:

- **Corto plazo:** Godot con su renderer **Mobile sobre Vulkan**, que ya es el
  camino soportado en Android y sirve de baseline funcional.
- **Objetivo:** integrar **Filament** como renderer del viewport 3D de la
  herramienta de animación, usando su backend **Vulkan**.
- **Enfoque:** Filament renderiza a una textura offscreen que se compone en la
  UI de Godot. Godot conserva el editor, la timeline y los datos de animación;
  Filament se encarga del preview PBR. La sustitución total del
  `RenderingServer` se evalúa más adelante, no en M0/M1.

## Compilación

El build local en Termux/Android no está soportado. La compilación se hace
en GitHub Actions mediante el workflow
`.github/workflows/forge3d-android-editor.yml`, que produce un APK del editor
Android (arm64) como artefacto.

Para compilar localmente en un PC (Linux/macOS/Windows con toolchain):

```sh
scons platform=android target=editor arch=arm64 dev_mode=yes \
      module_text_server_fb_enabled=yes swappy=yes production=yes
cd platform/android/java
./gradlew generateGodotEditor
# APK en bin/android_editor_builds/
```

## Documentación

- `README.md`: documentación original de Godot.
- `CONTRIBUTING.md`: guía original de contribución.
- `LICENSE.txt`: licencia MIT original.
- `docs/RENDERER.md`: plan de integración de Filament.
