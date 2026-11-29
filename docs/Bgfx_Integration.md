# Integración de bgfx - Documentación Técnica PROFORMA

**Estado**: Documentación preliminar (FASE 5)
**Propósito**: Investigar la viabilidad de bgfx como tercer backend de renderizado para FORGE 3D

---

## 1. ¿Qué es bgfx?

**bgfx** es una biblioteca de renderizado multiplataforma, portable y de código abierto.

- **Licencia**: BSD-2-Clause
- **Repositorio**: https://github.com/bkaradzic/bgfx
- **Características principales**:
  - API de bajo nivel (similar a OpenGL/DirectX)
  - Soporte multiplataforma: Windows, macOS, Linux, Android, iOS, HTML5, etc.
  - Compatibilidad con múltiples APIs backend: Direct3D, OpenGL, Vulkan, Metal, WebGPU
  - Lightweight y fácil de integrar

---

## 2. Arquitectura de bgfx

```
Aplicación FORGE 3D
    │
    ▼
bgfx API (C++)
    │
    ▼
Contexto de renderizado
    │
    ▼
Backend nativo (D3D11/12, OpenGL, Vulkan, Metal)
```

### Componentes principales

1. **bgfx.h** - API principal
2. **bgfx.cpp** - Backend renderers
3. **imgui** - UI integrado (opcional)
4. **shader** - Compilación de shaders (SPIR-V, HLSL, GLSL)

---

## 3. Compatibilidad con Android

| Plataforma | API backend | Compatibilidad |
|--------------|-------------|----------------|
| Android 7+ (API 24+) | Vulkan, OpenGL ES 3.0+ | ✅ Compatibilidad completa |
| Android 5-6 (API 21-23) | OpenGL ES 3.0 | ✅ Compatibilidad limitada |
| Android 4.x | OpenGL ES 2.0 | ⚠️ Soporte mínimo |

### Requisitos para Android

- **NDK**: r18+ (recomendado r21+)
- **CMake**: 3.10+
- **API mínima**: Android API 16 (pero se recomienda 24+)
- **Permisos**: `android.permission.INTERNET` para compartir shaders

---

## 4. Integración nativa en Android

### Opción A: AAR precompilado (recomendado)

bgfx no distribuye oficialmente AARs para Android. Alternativas:

1. **Construir desde fuentes** usando CMake:
```gradle
// build.gradle
externalNativeBuild {
    cmake {
        path "src/main/cpp/CMakeLists.txt"
        version "3.10.2"
    }
}
```

2. **Usar prebuilts**:
```gradle
// Desde las releases de bgfx
implementation 'com.github.bkaradzic:bgfx:aar'
```

### Opción B: Módulo Godot integrado

Crear un módulo `modules/bgfx/` similar a `modules/godot_physics_3d/`:

```
modules/bgfx/
├── SCsub              # Construcción SCons
├── config.py          # Configuración del módulo
├── bgfx_renderer.cpp  # Wrapper del renderer
├── bgfx_renderer.h
├── bgfx_context.cpp   # Contexto Vulkan/OpenGL
└── CMakeLists.txt     # Para Android builds
```

---

## 5. Comparativa: Filament vs bgfx vs Godot Mobile

| Característica | Godot Mobile | Filament | bgfx |
|----------------|--------------|----------|------|
| **Licencia** | MIT | Apache 2.0 | BSD-2 |
| **Curva de aprendizaje** | Baja (integrado) | Media | Alta |
| **Documentación** | Excelente | Buena | Buena |
| **PBR** | Sí | Sí (avanzado) | Sí |
| **Sombras** | Básicas | Avanzadas | Personalizable |
| **GI** | Baked lightmaps | No | Personalizable |
| **Animación** | Completa | Sí (skeletal) | Sí |
| **Android** | ✔️ Optimizado | ✔️ Vulkan | ✔️ Multi-API |
| **Tamaño APK** | Mediano | Pequeño | Pequeño |

---

## 6. Ventajas de bgfx para FORGE 3D

### 6.1 Multi-API backend

bgfx permite elegir el mejor API disponible:
- **Vulkan** en dispositivos compatibles (mejor rendimiento)
- **OpenGL ES 3.0+** como fallback universal
- **Metal** en iOS (futuro)

### 6.2 Overhead reducido

bgfx está diseñado para ser ligero:
- Menos sobrecarga que Godot 4.x renderer
- Mejor rendimiento en móviles de gama media/baja
- Control manual de memoria y buffers

### 6.3 Filosofía modular

bgfx se puede integrar de forma parcial:
- Usar solo el subsystem de texturas
- Usar solo el subsystem de geometry
- Permite una migración gradual desde Godot

---

## 7. Limitaciones y desventajas

### 7.1 Desarrollo requerido

- ❌ No hay "render server" listo como en Godot
- ❌ Necesario implementar todo el pipeline de renderizado
- ❌ Material system propio (no compatible con Shaders de Godot)

### 7.2 Ecosistema

- ❌ Menos herramientas que Filament o Godot
- ❌ Menos documentación en español
- ❌ Comunidad más pequeña

### 7.3 Compatibilidad con escenas

- ❌ No se pueden cargar directamente escenas .tscn
- ❌ Necesario exportar a formatos binarios personalizados
- ❌ Animaciones deben convertirse a formatos de bgfx

---

## 8. Ruta de implementación propuesta

### Fase 1: Spike técnico (2-3 semanas)

1. **Crear módulo bgfx vacío**
   - `modules/bgfx/SCsub`
   - `modules/bgfx/config.py`

2. **Integrar bgfx como librería**
   - Añadir CMake build para Android
   - Descargar bgfx precompilado para arm64

3. **Crear clase de renderizador básico**
   ```cpp
   class BgfxRenderer : public RendererRD {
   public:
       BgfxRenderer();
       ~BgfxRenderer();
       
       bool initialize() override;
       void render_frame() override;
       void shutdown() override;
   };
   ```

### Fase 2: Pipeline básico (4-6 semanas)

1. **Gestión de texturas**
   - Cargar texturas desde Godot
   - Soporte para formats comunes (PNG, JPEG, KTX, ASTC)

2. **Geometry rendering**
   - VAO/VBO para mallas
   - Soporte para vertex colors y UVs

3. **Cámaras y viewport**
   - Proyección y vista
   - Sincronización con Godot camera

### Fase 3: Materiales PBR (4-6 semanas)

1. **Sistema de materiales**
   - BaseColor, Metallic, Roughness, Normal, Emissive
   - Textura + valores constantes

2. **Shaders**
   - Shader de referencia en GLSL/SPIR-V
   - Compilación automática

---

## 9. Recomendación

### Opción A: bgfx como experimental (recomendado a largo plazo)

✅ Ventajas:
- Mejor rendimiento en Android
- Control total sobre el pipeline
- Posibilidad de optimizar al máximo

❌ Desventajas:
- Tiempo de desarrollo elevado (3-6 meses)
- Riesgo de incompatibilidad con plugins Godot

### Opción B: bgfx como alternativa secundaria (recomendado para FASE 5)

✅ Ventajas:
- Mantener Filament como primera opción
- bgfx como "plan B" para dispositivos problemáticos
- Documentación preparada para futura integración

---

## 10. Conclusión

bgfx es una alternativa viable pero con un **costo de implementación muy alto**. Para FASE 5, se recomienda:

1. **No implementar** bgfx ahora
2. **Documentar** la arquitectura necesaria
3. **Mantener** Filament como único renderer adicional
4. **Revisar** bgfx en el futuro si Falient resulta insuficiente

---

## 11. Enlaces útiles

- **GitHub bgfx**: https://github.com/bkaradzic/bgfx
- **Documentación bgfx**: https://bkaradzic.github.io/bgfx
- **Tutoriales**: https://github.com/bkaradzic/bgfx/tree/master/examples
- **CMake Android**: https://github.com/bkaradzic/bgfx/blob/master/build/build.cmake.json
