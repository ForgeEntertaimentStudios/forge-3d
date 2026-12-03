/**************************************************************************/
/*  forge_tl_transport.cpp                                                */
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

#include "forge_tl_transport.h"

#include "core/object/callable_mp.h"
#include "scene/gui/button.h"
#include "scene/gui/label.h"

constexpr float TL_BTN = 48.0f;

ForgeTLTransport::ForgeTLTransport() {
	add_theme_constant_override("separation", 6);

	auto mk = [this](const String &p_text, const String &p_tip) {
		Button *b = memnew(Button);
		b->set_text(p_text);
		b->set_tooltip_text(p_tip);
		b->set_custom_minimum_size(Size2(TL_BTN, TL_BTN));
		b->set_focus_mode(Control::FOCUS_NONE);
		add_child(b);
		return b;
	};

	btn_jump_start = mk("|<", TTR("Ir al inicio"));
	btn_prev = mk("\u25C0", TTR("Fotograma anterior"));
	btn_play = mk("\u25B6", TTR("Reproducir / Pausar"));
	btn_next = mk("\u25B6", TTR("Fotograma siguiente"));
	btn_jump_end = mk(">|", TTR("Ir al final"));
	btn_loop = mk("\u21BB", TTR("Repetir"));

	btn_next->set_text("\u25B6");
	btn_play->set_toggle_mode(true);
	btn_loop->set_toggle_mode(true);

	btn_jump_start->connect("pressed", callable_mp(this, &ForgeTLTransport::_on_jump_start));
	btn_prev->connect("pressed", callable_mp(this, &ForgeTLTransport::_on_prev));
	btn_play->connect("pressed", callable_mp(this, &ForgeTLTransport::_on_play));
	btn_next->connect("pressed", callable_mp(this, &ForgeTLTransport::_on_next));
	btn_jump_end->connect("pressed", callable_mp(this, &ForgeTLTransport::_on_jump_end));
	btn_loop->connect("pressed", callable_mp(this, &ForgeTLTransport::_on_loop));

	lbl_frame = memnew(Label);
	lbl_frame->set_text("0");
	lbl_frame->set_custom_minimum_size(Size2(84, TL_BTN));
	lbl_frame->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
	add_child(lbl_frame);

	lbl_fps = memnew(Label);
	lbl_fps->set_text("30 fps");
	lbl_fps->set_custom_minimum_size(Size2(76, TL_BTN));
	lbl_fps->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
	add_child(lbl_fps);
}

void ForgeTLTransport::_on_jump_start() { emit_signal(SNAME("jump"), -1); }
void ForgeTLTransport::_on_prev() { emit_signal(SNAME("step"), -1); }
void ForgeTLTransport::_on_next() { emit_signal(SNAME("step"), 1); }
void ForgeTLTransport::_on_jump_end() { emit_signal(SNAME("jump"), 1); }

void ForgeTLTransport::_on_play() {
	emit_signal(SNAME("play_toggled"), btn_play->is_pressed());
}

void ForgeTLTransport::_on_loop() {
	emit_signal(SNAME("loop_toggled"), btn_loop->is_pressed());
}

void ForgeTLTransport::set_playing(bool p_playing) {
	btn_play->set_pressed_no_signal(p_playing);
	btn_play->set_text(p_playing ? "II" : "\u25B6");
}

void ForgeTLTransport::set_loop(bool p_loop) {
	btn_loop->set_pressed_no_signal(p_loop);
}

void ForgeTLTransport::set_frame_text(const String &p_text) {
	lbl_frame->set_text(p_text);
}

void ForgeTLTransport::set_fps_text(const String &p_text) {
	lbl_fps->set_text(p_text);
}

void ForgeTLTransport::_bind_methods() {
	ADD_SIGNAL(MethodInfo("play_toggled", PropertyInfo(Variant::BOOL, "playing")));
	ADD_SIGNAL(MethodInfo("step", PropertyInfo(Variant::INT, "direction")));
	ADD_SIGNAL(MethodInfo("jump", PropertyInfo(Variant::INT, "direction")));
	ADD_SIGNAL(MethodInfo("loop_toggled", PropertyInfo(Variant::BOOL, "loop")));
}
