/**************************************************************************/
/*  forge_render_panel.h                                                  */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             FORGE 3D                                   */
/*                        Forge Entertaiment Studios                      */
/*                                                                        */
/* Copyright (c) 2026 FORGE Entertainment Studios. All rights reserved.   */
/*                                                                        */
/* Proprietary FORGE 3D component. Distributed under the FORGE 3D         */
/* proprietary license. Third-party code remains under its own license.   */
/*                                                                        */
/* Based on Godot Engine (MIT) - see LICENSE.txt and THIRD_PARTY_LICENSES */
/**************************************************************************/

#pragma once

#include "core/variant/variant.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/progress_bar.h"

class Label;
class HBoxContainer;
class VBoxContainer;

/**
 * ForgeRenderPanel — hoja a pantalla completa para configurar y lanzar el
 * render de la animación. Solo interfaz y lógica de botones en esta fase:
 * el render real queda pendiente (TODO) para Movie Maker y Filament.
 *
 * Estructura (de arriba abajo):
 *  1. Título "Renderizar" + botón cerrar (X).
 *  2. Motor: Movie Maker | Filament (selección única).
 *  3. Resolución: 720p | 1080p (defecto) | 1440p.
 *  4. FPS: 24 | 30 (defecto) | 60.
 *  5. Rango: Inicio y Fin (defecto: duración de la Forge Timeline).
 *  6. Suavizado: Off | MSAA 2x (defecto) | MSAA 4x.
 *  7. Salida: formato MP4 y carpeta de destino.
 *  8. Botón grande "Renderizar".
 *  9. Barra de progreso "Cuadro X de Y" + botón "Cancelar".
 */
class ForgeRenderPanel : public PanelContainer {
	GDCLASS(ForgeRenderPanel, PanelContainer);

public:
	enum RenderEngine {
		ENGINE_MOVIE_MAKER = 0,
		ENGINE_FILAMENT,
	};

	enum Resolution {
		RES_720P = 0,
		RES_1080P,
		RES_1440P,
	};

	enum Fps {
		FPS_24 = 0,
		FPS_30,
		FPS_60,
	};

	enum AntiAliasing {
		AA_OFF = 0,
		AA_MSAA_2X,
		AA_MSAA_4X,
	};

private:
	// Selección actual.
	RenderEngine engine = ENGINE_MOVIE_MAKER;
	Resolution resolution = RES_1080P;
	Fps fps = FPS_30;
	AntiAliasing aa = AA_MSAA_2X;

	// Estado del render.
	bool rendering = false;
	double range_start = 0.0;
	double range_end = 1.0;
	int total_frames = 0;
	int current_frame = 0;

	// Widgets.
	Button *close_button = nullptr;

	Button *engine_buttons[2] = { nullptr, nullptr };
	Button *res_buttons[3] = { nullptr, nullptr, nullptr };
	Button *fps_buttons[3] = { nullptr, nullptr, nullptr };
	Button *aa_buttons[3] = { nullptr, nullptr, nullptr };

	Label *range_start_label = nullptr;
	Label *range_end_label = nullptr;
	Label *output_format_label = nullptr;
	Label *output_dir_label = nullptr;
	Label *progress_label = nullptr;

	Button *render_button = nullptr;
	Button *cancel_button = nullptr;
	ProgressBar *progress_bar = nullptr;

	// Utilidades de construcción.
	Button *_make_button(const String &p_text, const String &p_tip);
	VBoxContainer *_make_group(const String &p_caption, const String &p_subtitle = String());
	HBoxContainer *_make_row(const String &p_caption);
	void _select(Button **p_group, int p_index, int p_count);
	void _refresh_selection_styles();

	// Callbacks.
	void _on_close_pressed();
	void _on_engine_selected(int p_engine);
	void _on_resolution_selected(int p_res);
	void _on_fps_selected(int p_fps);
	void _on_aa_selected(int p_aa);
	void _on_render_pressed();
	void _on_cancel_pressed();

	// Lógica.
	void _update_range_defaults();
	void _start_render();
	void _cancel_render();
	void _set_ui_locked(bool p_locked);
	void _progress_tick();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	// Valores configurados (para el render real de la siguiente fase).
	RenderEngine get_engine() const { return engine; }
	Resolution get_resolution() const { return resolution; }
	Fps get_fps() const { return fps; }
	AntiAliasing get_anti_aliasing() const { return aa; }
	double get_range_start() const { return range_start; }
	double get_range_end() const { return range_end; }
	bool is_rendering() const { return rendering; }

	// TODO(forge): conectar con el render real.
	//  - Movie Maker: usar el pipeline estable existente.
	//  - Filament: usar modules/forge_filament.
	void set_timeline_duration(double p_duration);

	ForgeRenderPanel();
};

VARIANT_ENUM_CAST(ForgeRenderPanel::RenderEngine);
VARIANT_ENUM_CAST(ForgeRenderPanel::Resolution);
VARIANT_ENUM_CAST(ForgeRenderPanel::Fps);
VARIANT_ENUM_CAST(ForgeRenderPanel::AntiAliasing);
