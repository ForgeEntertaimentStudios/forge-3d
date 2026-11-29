# Forge 3D by F.E.S

<p align="center">
  <img src="platform/android/java/editor/src/main/res/drawable/forge3d_logo.png" width="280" alt="Forge 3D logo">
</p>

**Forge 3D** es una herramienta de **animación 3D mobile-first** construida como
fork de **Godot Engine 4.7.2-stable**. El objetivo es convertir el editor en un
estudio de animación 3D —timeline, dope sheet, curvas, IK, retargeting y preview
PBR— en lugar de un motor para videojuegos.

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

---

Licencia MIT. Ver [`LICENSE.txt`](LICENSE.txt).
