# Forge 3D by F.E.S

<p align="center">
  <img src="platform/android/java/editor/src/main/res/drawable/forge3d_logo.png" width="280" alt="Forge 3D logo">
</p>

**Forge 3D** es una herramienta de **animación 3D mobile-first** construida como
fork de **Godot Engine 4.7.2-stable**. El objetivo es convertir el editor en un
estudio de animación 3D —timeline, dope sheet, curvas, IK, retargeting y preview
PBR— en lugar de un motor para videojuegos.

- **Nombre:** Forge 3D by F.E.S
- **Estudio:** Forge Entertaiment Studios (F.E.S)
- **Repositorio:** [`ForgeEntertaimentStudios/forge-3d`](https://github.com/ForgeEntertaimentStudios/forge-3d)
- **Base:** Godot Engine 4.7.2-stable (MIT)
- **Plataforma objetivo:** Android arm64
- **Renderer:** Godot Mobile (Vulkan) + integración planificada de Google Filament

## Descargar

APK release para Android arm64:

- [Última release](https://github.com/ForgeEntertaimentStudios/forge-3d/releases/latest)
- Package ID: `com.forge3d.editor`
- Nombre de la app: **Forge 3D**

## Estado del proyecto

| Fase | Objetivo | Estado |
|------|----------|--------|
| M0 | Fork, CI y APK Android | Completado |
| M1 | Rebranding + workspace de animación | En curso |
| M2 | Mejoras de animación (timeline, curvas, IK, poses, retargeting) | Pendiente |
| M3 | Render/export de video y presets | Pendiente |
| R0 | Spike de Filament (Vulkan) en Android | Pendiente |
| R1 | Puente de textura Filament → Godot | Pendiente |
| R2 | Sincronizar escena/cámara/animación con Filament | Pendiente |

Ver [`FORGE3D.md`](FORGE3D.md) para la hoja de ruta completa y
[`docs/RENDERER.md`](docs/RENDERER.md) para el plan del renderer.

## Compilar

El build se realiza en GitHub Actions; Termux/Android no soporta el build local
del motor. El workflow `.github/workflows/forge3d-android-editor.yml` genera un
APK release arm64 y lo publica en **Releases** al crear un tag `v*`.

Para compilar en un PC:

```sh
scons platform=android target=editor arch=arm64 \
      production=yes store_release=yes \
      module_text_server_fb_enabled=yes swappy=yes
cd platform/android/java
./gradlew generateGodotEditor
```

## Licencia y atribución

Forge 3D se distribuye bajo la licencia **MIT**. Conserva los avisos de
copyright originales de Godot Engine y de Google Filament (Apache 2.0).

Este proyecto **no está afiliado ni respaldado por la Godot Foundation**.
"Godot" es una marca registrada de la Godot Foundation. El README original de
Godot se conserva en [`GODOT_README.md`](GODOT_README.md) como referencia del
upstream.
