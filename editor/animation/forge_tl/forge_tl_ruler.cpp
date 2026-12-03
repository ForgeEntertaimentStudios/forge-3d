/**************************************************************************/
/*  forge_tl_ruler.cpp                                                    */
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

#include "forge_tl_ruler.h"

#include "core/math/math_funcs.h"
#include "core/string/ustring.h"
#include "scene/resources/animation.h"

constexpr float TL_RULER_H = 34.0f;

ForgeTLRuler::ForgeTLRuler() {
	set_custom_minimum_size(Size2(0, TL_RULER_H));
	set_clip_contents(true);
	set_focus_mode(Control::FOCUS_NONE);
}

float ForgeTLRuler::_time_to_x(double p_time) const {
	return float(p_time) * pixels_per_second - scroll_offset;
}

double ForgeTLRuler::_x_to_time(float p_x) const {
	return double(p_x + scroll_offset) / double(pixels_per_second);
}

double ForgeTLRuler::_snap(double p_time) const {
	if (fps <= 0.0) {
		return p_time;
	}
	return Math::round(p_time * fps) / fps;
}

void ForgeTLRuler::set_animation(const Ref<Animation> &p_animation) {
	animation = p_animation;
	if (animation.is_valid()) {
		length = MAX(animation->get_length(), 0.001);
	}
	queue_redraw();
}

void ForgeTLRuler::set_time(double p_time) {
	time = CLAMP(p_time, 0.0, length);
	queue_redraw();
}

void ForgeTLRuler::set_length(double p_length) {
	length = MAX(p_length, 0.001);
	queue_redraw();
}

void ForgeTLRuler::set_fps(double p_fps) {
	fps = p_fps;
	queue_redraw();
}

void ForgeTLRuler::set_pixels_per_second(float p_pps) {
	pixels_per_second = p_pps;
	queue_redraw();
}

void ForgeTLRuler::set_scroll_offset(float p_offset) {
	scroll_offset = MAX(p_offset, 0.0f);
	queue_redraw();
}

void ForgeTLRuler::gui_input(const Ref<InputEvent> &p_event) {
	Ref<InputEventScreenTouch> st = p_event;
	if (st.is_valid()) {
		if (st->is_pressed()) {
			if (touch_a.x < 0.0f) {
				touch_a = Vector2(st->get_position().x, st->get_index());
				dragging = true;
				set_time(_snap(_x_to_time(st->get_position().x)));
				emit_signal(SNAME("time_changed"), time);
			} else if (touch_b.x < 0.0f) {
				touch_b = Vector2(st->get_position().x, st->get_index());
				two_finger = true;
				dragging = false;
				pinch_dist = MAX(Math::abs(touch_b.x - touch_a.x), 1.0f);
				pinch_pps = pixels_per_second;
				pinch_scroll = scroll_offset;
				pinch_anchor_time = _x_to_time(touch_a.x);
			}
		} else {
			if (st->get_index() == touch_a.y) {
				touch_a = touch_b;
				touch_b = Vector2(-1, -1);
				two_finger = false;
				dragging = touch_a.x >= 0.0f;
			} else if (st->get_index() == touch_b.y) {
				touch_b = Vector2(-1, -1);
				two_finger = false;
				dragging = touch_a.x >= 0.0f;
			}
		}
		accept_event();
		return;
	}

	Ref<InputEventScreenDrag> sd = p_event;
	if (sd.is_valid()) {
		if (two_finger) {
			if (sd->get_index() == touch_a.y) {
				touch_a.x = sd->get_position().x;
			} else if (sd->get_index() == touch_b.y) {
				touch_b.x = sd->get_position().x;
			}
			const float dist = MAX(Math::abs(touch_b.x - touch_a.x), 1.0f);
			pixels_per_second = CLAMP(pinch_pps * (dist / pinch_dist), 5.0f, 4000.0f);
			// Mantener el tiempo anclado bajo el primer dedo.
			scroll_offset = float(pinch_anchor_time) * pixels_per_second - touch_a.x;
			queue_redraw();
			emit_signal(SNAME("view_changed"), pixels_per_second, scroll_offset);
		} else if (dragging && sd->get_index() == touch_a.y) {
			set_time(_snap(_x_to_time(sd->get_position().x)));
			emit_signal(SNAME("time_changed"), time);
		}
		accept_event();
		return;
	}

	Ref<InputEventMouseButton> mb = p_event;
	if (mb.is_valid()) {
		if (mb->get_button_index() == MouseButton::WHEEL_UP || mb->get_button_index() == MouseButton::WHEEL_DOWN) {
			const float factor = mb->get_button_index() == MouseButton::WHEEL_UP ? 1.15f : 1.0f / 1.15f;
			pixels_per_second = CLAMP(pixels_per_second * factor, 5.0f, 4000.0f);
			emit_signal(SNAME("view_changed"), pixels_per_second, scroll_offset);
			queue_redraw();
			accept_event();
			return;
		}
		if (mb->get_button_index() == MouseButton::LEFT) {
			dragging = mb->is_pressed();
			if (dragging) {
				set_time(_snap(_x_to_time(mb->get_position().x)));
				emit_signal(SNAME("time_changed"), time);
			}
			accept_event();
			return;
		}
	}

	Ref<InputEventMouseMotion> mm = p_event;
	if (mm.is_valid() && dragging) {
		set_time(_snap(_x_to_time(mm->get_position().x)));
		emit_signal(SNAME("time_changed"), time);
		accept_event();
	}
}

void ForgeTLRuler::_notification(int p_what) {
	if (p_what != NOTIFICATION_DRAW) {
		return;
	}
	const Ref<Font> font = get_theme_default_font();
	const int fs = get_theme_default_font_size();
	const Size2 size = get_size();

	draw_rect(Rect2(Point2(), size), Color(0.15f, 0.16f, 0.18f), true);

	// Marcas cada N fotogramas, etiquetas cada 2^potencia que quepa.
	double step = 1.0;
	while (step * pixels_per_second < 60.0) {
		step *= 2.0;
	}
	const double max_t = _x_to_time(size.x);
	for (double t = 0.0; t <= max_t; t += step) {
		const float x = _time_to_x(t);
		draw_line(Vector2(x, TL_RULER_H - 9.0f), Vector2(x, TL_RULER_H), Color(0.40f, 0.43f, 0.48f), 1.0f);
		draw_string(font, Vector2(x + 3.0f, TL_RULER_H - 10.0f), String::num(t, step < 1.0 ? 1 : 0), HORIZONTAL_ALIGNMENT_LEFT, -1.0f, fs, Color(0.76f, 0.79f, 0.83f));
	}

	// Cabezal.
	const float px = _time_to_x(time);
	draw_line(Vector2(px, 0.0f), Vector2(px, TL_RULER_H), Color(0.35f, 0.72f, 1.0f), 2.0f);
	draw_circle(Vector2(px, TL_RULER_H - 8.0f), 8.0f, Color(0.35f, 0.72f, 1.0f));
}

void ForgeTLRuler::_bind_methods() {
	ADD_SIGNAL(MethodInfo("time_changed", PropertyInfo(Variant::FLOAT, "time")));
	ADD_SIGNAL(MethodInfo("view_changed", PropertyInfo(Variant::FLOAT, "pixels_per_second"), PropertyInfo(Variant::FLOAT, "scroll_offset")));
}
