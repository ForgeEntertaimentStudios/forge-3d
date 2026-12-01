/**************************************************************************/
/*  forge_transport_bar.cpp                                               */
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

#include "forge_transport_bar.h"

#include "core/object/callable_mp.h"
#include "core/string/ustring.h"
#include "core/variant/variant.h"
#include "scene/gui/button.h"
#include "scene/gui/label.h"

// Tamaño mínimo táctil: 48 dp.
constexpr float BTN_MIN = 48.0f;

ForgeTransportBar::ForgeTransportBar() {
	add_theme_constant_override("separation", 8);

	auto btn = [this](const String &p_text, const String &p_tip) {
		Button *b = memnew(Button);
		b->set_text(p_text);
		b->set_tooltip_text(p_tip);
		b->set_custom_minimum_size(Size2(BTN_MIN, BTN_MIN));
		b->set_focus_mode(Control::FOCUS_NONE);
		add_child(b);
		return b;
	};

	btn_frame_prev = btn("|<", TTR("Fotograma anterior"));
	btn_play = btn("\u25B6", TTR("Reproducir / Pausar"));
	btn_frame_next = btn(">|", TTR("Fotograma siguiente"));
	btn_loop = btn("\u21BB", TTR("Repetir"));

	btn_play->set_toggle_mode(true);
	btn_loop->set_toggle_mode(true);

	btn_play->connect("pressed", callable_mp(this, &ForgeTransportBar::_on_play_pressed));
	btn_frame_prev->connect("pressed", callable_mp(this, &ForgeTransportBar::_on_prev_pressed));
	btn_frame_next->connect("pressed", callable_mp(this, &ForgeTransportBar::_on_next_pressed));
	btn_loop->connect("pressed", callable_mp(this, &ForgeTransportBar::_on_loop_pressed));

	lbl_time = memnew(Label);
	lbl_time->set_text("0.00 s");
	lbl_time->set_custom_minimum_size(Size2(90, BTN_MIN));
	lbl_time->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
	add_child(lbl_time);

	lbl_fps = memnew(Label);
	lbl_fps->set_text("30 fps");
	lbl_fps->set_custom_minimum_size(Size2(70, BTN_MIN));
	lbl_fps->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
	add_child(lbl_fps);
}

void ForgeTransportBar::_on_play_pressed() {
	emit_signal(SNAME("play_toggled"), btn_play->is_pressed());
}

void ForgeTransportBar::_on_prev_pressed() {
	emit_signal(SNAME("step"), -1);
}

void ForgeTransportBar::_on_next_pressed() {
	emit_signal(SNAME("step"), 1);
}

void ForgeTransportBar::_on_loop_pressed() {
	emit_signal(SNAME("loop_toggled"), btn_loop->is_pressed());
}

void ForgeTransportBar::set_playing(bool p_playing) {
	btn_play->set_pressed_no_signal(p_playing);
	btn_play->set_text(p_playing ? "II" : "\u25B6");
}

void ForgeTransportBar::set_loop(bool p_loop) {
	btn_loop->set_pressed_no_signal(p_loop);
}

void ForgeTransportBar::set_time_text(const String &p_text) {
	lbl_time->set_text(p_text);
}

void ForgeTransportBar::set_fps_text(const String &p_text) {
	lbl_fps->set_text(p_text);
}

void ForgeTransportBar::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_THEME_CHANGED: {
			// Los iconos se toman del tema si existen; si no, queda el texto.
		} break;
		default:
			break;
	}
}

void ForgeTransportBar::_bind_methods() {
	ADD_SIGNAL(MethodInfo("play_toggled", PropertyInfo(Variant::BOOL, "playing")));
	ADD_SIGNAL(MethodInfo("step", PropertyInfo(Variant::INT, "direction")));
	ADD_SIGNAL(MethodInfo("loop_toggled", PropertyInfo(Variant::BOOL, "loop")));
}
