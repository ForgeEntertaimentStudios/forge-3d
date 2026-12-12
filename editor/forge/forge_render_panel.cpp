/**************************************************************************/
/*  forge_render_panel.cpp                                                */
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

#include "forge_render_panel.h"

#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "core/os/os.h"
#include "scene/gui/margin_container.h"
#include "scene/resources/style_box.h"
#include "core/string/ustring.h"
#include "editor/editor_string_names.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/label.h"

// Alto minimo tactil: 48 dp escalado por el tema del editor.
static inline float forge_touch_h() {
	return 48.0f * EDSCALE;
}

Button *ForgeRenderPanel::_make_button(const String &p_text, const String &p_tip) {
	Button *b = memnew(Button);
	b->set_text(p_text);
	b->set_tooltip_text(p_tip);
	b->set_custom_minimum_size(Size2(0, forge_touch_h()));
	b->set_focus_mode(Control::FOCUS_NONE);
	return b;
}

VBoxContainer *ForgeRenderPanel::_make_group(const String &p_caption, const String &p_subtitle) {
	VBoxContainer *group = memnew(VBoxContainer);
	group->add_theme_constant_override("separation", 6);

	Label *cap = memnew(Label);
	cap->set_text(p_caption);
	cap->add_theme_color_override("font_color", Color(0.72f, 0.74f, 0.78f));
	group->add_child(cap);

	if (!p_subtitle.is_empty()) {
		Label *sub = memnew(Label);
		sub->set_text(p_subtitle);
		sub->add_theme_color_override("font_color", Color(0.52f, 0.54f, 0.58f));
		group->add_child(sub);
	}
	return group;
}

HBoxContainer *ForgeRenderPanel::_make_row(const String &p_caption) {
	HBoxContainer *row = memnew(HBoxContainer);
	row->add_theme_constant_override("separation", 8);
	return row;
}

void ForgeRenderPanel::_select(Button **p_group, int p_index, int p_count) {
	for (int i = 0; i < p_count; i++) {
		p_group[i]->set_pressed_no_signal(i == p_index);
	}
	_refresh_selection_styles();
}

void ForgeRenderPanel::_refresh_selection_styles() {
	auto style = [this](Button *b) {
		if (b->is_pressed()) {
			b->add_theme_style_override("normal", get_theme_stylebox(SNAME("ButtonPressed"), EditorStringName(EditorStyles)));
		} else {
			b->add_theme_style_override("normal", get_theme_stylebox(SNAME("ButtonNormal"), EditorStringName(EditorStyles)));
		}
	};
	style(engine_buttons[0]);
	style(engine_buttons[1]);
	for (int i = 0; i < 3; i++) {
		style(res_buttons[i]);
		style(fps_buttons[i]);
		style(aa_buttons[i]);
	}
}

ForgeRenderPanel::ForgeRenderPanel() {
	// Ancho de hoja: casi pantalla completa, con margenes comodos.
	set_custom_minimum_size(Size2(560.0f * EDSCALE, 0));

	VBoxContainer *root = memnew(VBoxContainer);
	root->add_theme_constant_override("separation", 12);
	add_child(root);

	MarginContainer *margin = memnew(MarginContainer);
	margin->add_theme_constant_override("margin_left", int(16 * EDSCALE));
	margin->add_theme_constant_override("margin_right", int(16 * EDSCALE));
	margin->add_theme_constant_override("margin_top", int(16 * EDSCALE));
	margin->add_theme_constant_override("margin_bottom", int(16 * EDSCALE));
	root->add_child(margin);

	VBoxContainer *content = memnew(VBoxContainer);
	content->add_theme_constant_override("separation", 12);
	margin->add_child(content);

	// 1. Titulo + cerrar.
	HBoxContainer *title_row = memnew(HBoxContainer);
	content->add_child(title_row);

	Label *title = memnew(Label);
	title->set_text(TTR("Renderizar"));
	title->add_theme_font_size_override("font_size", int(22 * EDSCALE));
	title->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	title->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
	title_row->add_child(title);

	close_button = _make_button("X", TTR("Cerrar"));
	close_button->set_custom_minimum_size(Size2(forge_touch_h(), forge_touch_h()));
	close_button->connect("pressed", callable_mp(this, &ForgeRenderPanel::_on_close_pressed));
	title_row->add_child(close_button);

	// 2. Motor.
	// Motor: etiqueta + subtitulo, luego botones.
	HBoxContainer *engine_row = _make_row("");
	engine_buttons[0] = _make_button(TTR("Movie Maker"), TTR("Motor estable de grabacion."));
	engine_buttons[1] = _make_button(TTR("Filament"), TTR("Motor Google Filament."));
	engine_buttons[0]->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	engine_buttons[1]->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	engine_buttons[0]->connect("pressed", callable_mp(this, &ForgeRenderPanel::_on_engine_selected).bind(0));
	engine_buttons[1]->connect("pressed", callable_mp(this, &ForgeRenderPanel::_on_engine_selected).bind(1));
	engine_row->add_child(engine_buttons[0]);
	engine_row->add_child(engine_buttons[1]);
	VBoxContainer *engine_group = _make_group(TTR("Motor"), TTR("Estable y rapido"));
	engine_group->add_child(engine_row);
	content->add_child(engine_group);

	// 3. Resolucion.
	HBoxContainer *res_row = _make_row(TTR("Resolucion"));
	res_buttons[0] = _make_button("720p", "");
	res_buttons[1] = _make_button("1080p", "");
	res_buttons[2] = _make_button("1440p", "");
	for (int i = 0; i < 3; i++) {
		res_buttons[i]->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		res_buttons[i]->connect("pressed", callable_mp(this, &ForgeRenderPanel::_on_resolution_selected).bind(i));
		res_row->add_child(res_buttons[i]);
	}
	VBoxContainer *res_group = _make_group(TTR("Resolucion"));
	res_group->add_child(res_row);
	content->add_child(res_group);

	// 4. FPS.
	HBoxContainer *fps_row = _make_row(TTR("Cuadros por segundo"));
	fps_buttons[0] = _make_button("24", "");
	fps_buttons[1] = _make_button("30", "");
	fps_buttons[2] = _make_button("60", "");
	for (int i = 0; i < 3; i++) {
		fps_buttons[i]->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		fps_buttons[i]->connect("pressed", callable_mp(this, &ForgeRenderPanel::_on_fps_selected).bind(i));
		fps_row->add_child(fps_buttons[i]);
	}
	VBoxContainer *fps_group = _make_group(TTR("Cuadros por segundo"));
	fps_group->add_child(fps_row);
	content->add_child(fps_group);

	// 5. Rango.
	HBoxContainer *range_row = _make_row(TTR("Rango"));
	{
		Label *l1 = memnew(Label);
		l1->set_text(TTR("Inicio"));
		l1->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
		range_row->add_child(l1);
		range_start_label = memnew(Label);
		range_start_label->set_text("0:00");
		range_start_label->set_custom_minimum_size(Size2(90 * EDSCALE, forge_touch_h()));
		range_start_label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
		range_row->add_child(range_start_label);

		Label *l2 = memnew(Label);
		l2->set_text(TTR("Fin"));
		l2->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
		range_row->add_child(l2);
		range_end_label = memnew(Label);
		range_end_label->set_text("0:05");
		range_end_label->set_custom_minimum_size(Size2(90 * EDSCALE, forge_touch_h()));
		range_end_label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
		range_row->add_child(range_end_label);
	}
	VBoxContainer *range_group = _make_group(TTR("Rango"));
	range_group->add_child(range_row);
	content->add_child(range_group);

	// 6. Suavizado.
	HBoxContainer *aa_row = _make_row(TTR("Suavizado"));
	aa_buttons[0] = _make_button(TTR("Off"), "");
	aa_buttons[1] = _make_button("MSAA 2x", "");
	aa_buttons[2] = _make_button("MSAA 4x", "");
	for (int i = 0; i < 3; i++) {
		aa_buttons[i]->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		aa_buttons[i]->connect("pressed", callable_mp(this, &ForgeRenderPanel::_on_aa_selected).bind(i));
		aa_row->add_child(aa_buttons[i]);
	}
	VBoxContainer *aa_group = _make_group(TTR("Suavizado"));
	aa_group->add_child(aa_row);
	content->add_child(aa_group);

	// 7. Salida.
	HBoxContainer *out_row = _make_row(TTR("Salida"));
	output_format_label = memnew(Label);
	output_format_label->set_text(TTR("MP4 - Peliculas/Forge3D"));
	output_format_label->set_custom_minimum_size(Size2(150 * EDSCALE, forge_touch_h()));
	output_format_label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
	out_row->add_child(output_format_label);

	output_dir_label = memnew(Label);
	output_dir_label->set_text(TTR("Carpeta: user://renders"));
	output_dir_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	output_dir_label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
	out_row->add_child(output_dir_label);
	content->add_child(out_row);

	// 8. Boton grande Renderizar.
	render_button = _make_button(TTR("Renderizar"), TTR("Iniciar el render."));
	render_button->set_custom_minimum_size(Size2(0, forge_touch_h() * 1.4f));
	render_button->add_theme_font_size_override("font_size", int(18 * EDSCALE));
	render_button->connect("pressed", callable_mp(this, &ForgeRenderPanel::_on_render_pressed));
	content->add_child(render_button);

	// 9. Progreso + Cancelar.
	progress_bar = memnew(ProgressBar);
	progress_bar->set_custom_minimum_size(Size2(0, forge_touch_h() * 0.8f));
	progress_bar->set_show_percentage(false);
	content->add_child(progress_bar);

	progress_label = memnew(Label);
	progress_label->set_text(TTR("Cuadro 0 de 0"));
	progress_label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
	content->add_child(progress_label);

	cancel_button = _make_button(TTR("Cancelar"), TTR("Cancelar el render en curso."));
	cancel_button->connect("pressed", callable_mp(this, &ForgeRenderPanel::_on_cancel_pressed));
	cancel_button->set_disabled(true);
	content->add_child(cancel_button);

	// Valores por defecto.
	_select(engine_buttons, engine, 2);
	_select(res_buttons, resolution, 3);
	_select(fps_buttons, fps, 3);
	_select(aa_buttons, aa, 3);
	_update_range_defaults();
}

void ForgeRenderPanel::set_timeline_duration(double p_duration) {
	range_end = MAX(p_duration, 0.001);
	if (!rendering) {
		_update_range_defaults();
	}
}

void ForgeRenderPanel::_update_range_defaults() {
	range_start = 0.0;
	if (range_end <= 0.0) {
		range_end = 1.0;
	}
	auto fmt = [](double t) {
		int total = int(Math::round(t));
		return vformat("%d:%02d", total / 60, total % 60);
	};
	range_start_label->set_text(fmt(range_start));
	range_end_label->set_text(fmt(range_end));
}

void ForgeRenderPanel::_on_close_pressed() {
	if (rendering) {
		return;
	}
	hide();
}

void ForgeRenderPanel::_on_engine_selected(int p_engine) {
	if (rendering) {
		return;
	}
	engine = p_engine == 0 ? ENGINE_MOVIE_MAKER : ENGINE_FILAMENT;
	_select(engine_buttons, engine, 2);
}

void ForgeRenderPanel::_on_resolution_selected(int p_res) {
	if (rendering) {
		return;
	}
	resolution = p_res == 0 ? RES_720P : (p_res == 1 ? RES_1080P : RES_1440P);
	_select(res_buttons, resolution, 3);
}

void ForgeRenderPanel::_on_fps_selected(int p_fps) {
	if (rendering) {
		return;
	}
	fps = p_fps == 0 ? FPS_24 : (p_fps == 1 ? FPS_30 : FPS_60);
	_select(fps_buttons, fps, 3);
}

void ForgeRenderPanel::_on_aa_selected(int p_aa) {
	if (rendering) {
		return;
	}
	aa = p_aa == 0 ? AA_OFF : (p_aa == 1 ? AA_MSAA_2X : AA_MSAA_4X);
	_select(aa_buttons, aa, 3);
}

void ForgeRenderPanel::_on_render_pressed() {
	if (rendering) {
		return;
	}
	_start_render();
}

void ForgeRenderPanel::_on_cancel_pressed() {
	if (!rendering) {
		return;
	}
	_cancel_render();
}

void ForgeRenderPanel::_start_render() {
	// Filament: lanza el render real en la Activity de Android.
	if (engine == ENGINE_FILAMENT) {
#ifdef ANDROID_ENABLED
		int w = 1280, h = 720;
		switch (resolution) {
			case RES_720P: w = 1280; h = 720; break;
			case RES_1080P: w = 1920; h = 1080; break;
			case RES_1440P: w = 2560; h = 1440; break;
		}
		int fps_value = fps == FPS_24 ? 24 : (fps == FPS_30 ? 30 : 60);
		int msaa = aa == AA_OFF ? 0 : (aa == AA_MSAA_2X ? 2 : 4);
		int seconds = (int)MAX(range_end - range_start, 1.0);
		String url = vformat("forgefilament://render?w=%d&h=%d&fps=%d&msaa=%d&seconds=%d", w, h, fps_value, msaa, seconds);
		OS::get_singleton()->shell_open(url);
		progress_label->set_text(TTR("Renderizando en Filament..."));
		return;
#else
		progress_label->set_text(TTR("Filament solo esta disponible en Android."));
		return;
#endif
	}

	rendering = true;
	current_frame = 0;

	double fps_value = fps == FPS_24 ? 24.0 : (fps == FPS_30 ? 30.0 : 60.0);
	total_frames = int(MAX(Math::round((range_end - range_start) * fps_value), 1.0));

	_set_ui_locked(true);
	progress_bar->set_max(total_frames);
	progress_bar->set_value(0);
	progress_label->set_text(vformat(TTR("Cuadro %d de %d"), 0, total_frames));

	// TODO(forge): Movie Maker real: usar el pipeline estable existente.
	// Por ahora el progreso es simulado para validar la interfaz.
	_progress_tick();
}

void ForgeRenderPanel::_cancel_render() {
	rendering = false;
	_set_ui_locked(false);
	progress_label->set_text(TTR("Render cancelado."));
}

void ForgeRenderPanel::_set_ui_locked(bool p_locked) {
	close_button->set_disabled(p_locked);
	engine_buttons[0]->set_disabled(p_locked);
	engine_buttons[1]->set_disabled(p_locked);
	for (int i = 0; i < 3; i++) {
		res_buttons[i]->set_disabled(p_locked);
		fps_buttons[i]->set_disabled(p_locked);
		aa_buttons[i]->set_disabled(p_locked);
	}
	render_button->set_disabled(p_locked);
	cancel_button->set_disabled(!p_locked);
}

void ForgeRenderPanel::_progress_tick() {
	if (!rendering) {
		return;
	}
	current_frame++;
	progress_bar->set_value(current_frame);
	progress_label->set_text(vformat(TTR("Cuadro %d de %d"), current_frame, total_frames));

	if (current_frame >= total_frames) {
		rendering = false;
		_set_ui_locked(false);
		progress_label->set_text(vformat(TTR("Render completado: %d cuadros."), total_frames));
	}
}

void ForgeRenderPanel::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_VISIBILITY_CHANGED: {
			if (is_visible_in_tree()) {
				_update_range_defaults();
				_refresh_selection_styles();
			}
		} break;
		default:
			break;
	}
}

void ForgeRenderPanel::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_timeline_duration", "duration"), &ForgeRenderPanel::set_timeline_duration);
	ClassDB::bind_method(D_METHOD("get_engine"), &ForgeRenderPanel::get_engine);
	ClassDB::bind_method(D_METHOD("get_resolution"), &ForgeRenderPanel::get_resolution);
	ClassDB::bind_method(D_METHOD("get_fps"), &ForgeRenderPanel::get_fps);
	ClassDB::bind_method(D_METHOD("get_anti_aliasing"), &ForgeRenderPanel::get_anti_aliasing);
	ClassDB::bind_method(D_METHOD("get_range_start"), &ForgeRenderPanel::get_range_start);
	ClassDB::bind_method(D_METHOD("get_range_end"), &ForgeRenderPanel::get_range_end);
	ClassDB::bind_method(D_METHOD("is_rendering"), &ForgeRenderPanel::is_rendering);
}
