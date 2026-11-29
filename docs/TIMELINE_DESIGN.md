# Timeline de Animación 3D - Diseño Profesional FORGE 3D

## Visión General

La timeline de animación 3D de FORGE 3D está diseñada para fluidez en dispositivos móviles Android, con una interfaz compacta y adaptable a pantallas táctiles.

## Estructura de la Timeline

### 1. Fila Principal por Objeto

Cada nodo/objeto de la escena tiene una fila principal en la timeline:

```
[Objeto] ▼
  ├── [Position]
  ├── [Rotation]  
  └── [Scale]
```

Al expandir un objeto, aparecen los canales Position, Rotation y Scale como sub-filas.

### 2. Implementación Técnica

#### Estructura de datos

```cpp
// Nuevo struct para agrupar tracks por nodo
struct NodeTrackGroup {
    String node_name;              // Nombre del nodo
    Vector<int> track_indices;     // Índices de tracks Position, Rotation, Scale
    bool expanded = false;         // Estado del grupo
    bool has_transform_tracks;     // Tiene tracks Transform?
};

// Mapa de grupos por nodo
HashMap<String, NodeTrackGroup> node_groups;
```

#### Modificaciones en _update_tracks()

El método `_update_tracks()` debe:

1. Agrupar tracks por nodo raíz (track_get_path)
2. Crear una fila principal con el nombre del nodo
3. Agregar canales expandibles para Position, Rotation, Scale
4. Mantener keyframes como diamantes (ya implementado)

### 3. UI Táctil

#### Gestos soportados

| Gesto | Acción |
|-------|--------|
| Drag horizontal | Desplazamiento de timeline |
| Pinch (2 dedos) | Zoom in/out de timeline |
| Tap en keyframe | Selección de keyframe |
| Long press | Insertar nuevo keyframe |
| Doble tap | Ver propiedades del keyframe |
| Swipe vertical | Navegar entre objetos |

#### Dimensiones táctiles

- Altura mínima de fila: 44dp (recomendación Android)
- Área de toque para expandir/colapsar: 48x48dp
- Separación entre keyframes: mínimo 12px a 100% zoom

### 4. Visualización de Keyframes

#### Tipos de keyframe

- **Diamante** (ya implementado): Keyframe animado
- **Cuadrado vacío**: Keyframe sin interpolación
- **Línea discontinua**: Segmento sin keyframes

#### Colores

| Estado | Color |
|--------|-------|
| Keyframe no seleccionado | #FFA726 (naranja claro) |
| Keyframe seleccionado | #FFB74D (naranja más claro) |
| Keyframe de control | #90CAF9 (azul) |
| Línea de tiempo | #607D8B (gris azulado) |

### 5. Controles de Reproducción

- **Play/Pause/Stop**: Controles dedicados (reemplazarán los actuales)
- **Head de reproducción**: Línea vertical movable
- **Rango visible**: Barra superior con zona de zoom

### 6. Compatibilidad con Android

- **Orientación**: Landscape recomendado (16:9)
- **Responsive**: Adapta anchos de columna a densidad DPI
- **Performance**: Cache de texture de timeline, evitar redraws completos

## Diagrama de Clases

```
AnimationTrackEditor
├── _update_tracks() -> Agrupa por nodo
├── _create_node_group(String node_name) -> Crea grupo
├── _add_track_to_group(NodeTrackGroup&, int track_idx) -> Añade track
├── _draw_track_header() -> Dibuja header del nodo
└── _draw_channel_track() -> Dibuja sub-track (Position/Rot/Scale)

Timeline (Control)
├── time_slider (HSlider)
├── play_pause_button
├── stop_button
├── frame_label (Label)
└── zoom_level (float, 0.1 - 2.0)
```

## Ruta de Implementación

### Fase 3.1: Estructura de Agrupación

1. Modificar `_update_tracks()` para detectar tracks de transformación
2. Crear estructura `NodeTrackGroup`
3. Agrupar tracks por nodo raíz

### Fase 3.2: UI de Expansión

1. Agregar botón expandir/contraer (triángulo)
2. Implementar animación de apertura/cierre
3. Ajustar altura de filas según expansión

### Fase 3.3: Optimización Mobile

1. Implementar caché de dibujo
2. Optimizar manejo de scroll
3. Ajustar densidad de keyframes para zoom

## Compatibilidad

- **Godot 4.x**: Usa la API AnimationPlayer estándar
- **Exportación**: Mantiene compatibilidad con formatos .tscn, .scn
- **Importación**: Soporta FBX, glTF 2.0

## Notas de Diseño

- La timeline profesional NO elimina la funcionalidad de Game View
- Los controles de reproducción se hidden en la FASE 2
- La timeline puede mostrarse oculta por defecto, accesible vía Dock
