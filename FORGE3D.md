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
| M0 | Fork, CI y APK Android compilando | Completado |
| M1 | Rebranding + workspace de animación | En curso |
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
`.github/workflows/forge3d-android-editor.yml`, que produce un APK **release**
del editor Android (arm64) como artefacto.

Flags del build release (optimizado, sin símbolos de depuración):

```sh
scons platform=android target=editor arch=arm64 \
      production=yes store_release=yes \
      module_text_server_fb_enabled=yes swappy=yes
cd platform/android/java
./gradlew generateGodotEditor
# APK en bin/android_editor_builds/android_editor-android-release.apk
```

- **Package ID:** `com.forge3d.editor` (release) / `com.forge3d.editor.forge3d_debug` (debug).
- **ABI:** solo `arm64-v8a`.
- **Optimización nativa:** `production=yes` (sin símbolos, compilación optimizada).
- **Firma:** si no hay keystore configurado, el APK release se firma con la
  clave de debug para poder instalarlo igualmente (no apto para Play Store).

### Firma de release con GitHub Secrets

Añadir en **Settings → Secrets and variables → Actions**:

| Secret | Contenido |
|--------|-----------|
| `GODOT_ANDROID_SIGN_KEYSTORE` | Keystore codificado en base64 |
| `GODOT_ANDROID_KEYSTORE_ALIAS` | Alias de la clave |
| `GODOT_ANDROID_SIGN_PASSWORD` | Contraseña del keystore/clave |

El workflow decodifica el keystore a un archivo temporal en el runner; nunca se
guarda en el repositorio. Si los tres secrets están presentes, el APK release
queda firmado con la clave de producción y conserva el package ID
`com.forge3d.editor`.

## Documentación

- `README.md`: documentación original de Godot.
- `CONTRIBUTING.md`: guía original de contribución.
- `LICENSE.txt`: licencia MIT original.
- `docs/RENDERER.md`: plan de integración de Filament.
