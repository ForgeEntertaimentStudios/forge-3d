/**************************************************************************/
/*  forge_head_ruler.cpp                                                  */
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

#include "forge_head_ruler.h"

#include "core/math/math_funcs.h"
#include "core/string/ustring.h"

constexpr float RULER_HEIGHT = 32.0f;
constexpr float LABEL_STEP_MIN_PX = 56.0f;

ForgeHeadRuler::ForgeHeadRuler() {
	set_custom_minimum_size(Size2(0, RULER_HEIGHT));
	set_clip_contents(true);
	set_focus_mode(Control::FOCUS_NONE);
}

float ForgeHeadRuler::_time_to_x(double p_time) const {
	return float(p_time) * pixels_per_second - scroll_offset;
}

double ForgeHeadRuler::_x_to_time(float p_x) const {
	return double(p_x + scroll_offset) / double(pixels_per_second);
}

double ForgeHeadRuler::_snap(double p_time) const {
	if (fps <= 0.0) {
		return p_time;
	}
	const double frame = Math::round(p_time * fps);
	return frame / fps;
}

void ForgeHeadRuler::set_time(double p_time) {
	time = CLAMP(p_time, 0.0, length);
	queue_redraw();
}

void ForgeHeadRuler::set_length(double p_length) {
	length = MAX(p_length, 0.001);
	queue_redraw();
}

void ForgeHeadRuler::set_fps(double p_fps) {
	fps = p_fps;
	queue_redraw();
}

void ForgeHeadRuler::set_pixels_per_second(float p_pps) {
	pixels_per_second = p_pps;
	queue_redraw();
}

void ForgeHeadRuler::set_scroll_offset(float p_offset) {
	scroll_offset = MAX(p_offset, 0.0f);
	queue_redraw();
}

void ForgeHeadRuler::gui_input(const Ref<InputEvent> &p_event) {
	// Arrastre del cabezal (ratón o un dedo) con snap a frames.
	Ref<InputEventMouseButton> mb = p_event;
	if (mb.is_valid() && mb->get_button_index() == MouseButton::LEFT) {
		dragging = mb->is_pressed();
		if (dragging) {
			set_time(_snap(_x_to_time(mb->get_position().x)));
			emit_signal(SNAME("time_changed"), time);
		}
		accept_event();
		return;
	}

	Ref<InputEventMouseMotion> mm = p_event;
	if (mm.is_valid() && dragging) {
		set_time(_snap(_x_to_time(mm->get_position().x)));
		emit_signal(SNAME("time_changed"), time);
		accept_event();
		return;
	}

	Ref<InputEventScreenTouch> st = p_event;
	if (st.is_valid()) {
		dragging = st->is_pressed();
		if (dragging) {
			set_time(_snap(_x_to_time(st->get_position().x)));
			emit_signal(SNAME("time_changed"), time);
		}
		accept_event();
		return;
	}

	Ref<InputEventScreenDrag> sd = p_event;
	if (sd.is_valid() && dragging) {
		set_time(_snap(_x_to_time(sd->get_position().x)));
		emit_signal(SNAME("time_changed"), time);
		accept_event();
		return;
	}
}

void ForgeHeadRuler::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_DRAW: {
			const Ref<Font> font = get_theme_default_font();
			const int font_size = get_theme_default_font_size();
			const Size2 size = get_size();

			// Fondo de la regla.
			draw_rect(Rect2(Point2(), size), Color(0.16f, 0.17f, 0.19f), true);

			// Marcas y etiquetas de tiempo.
			double step = 1.0;
			while (step * pixels_per_second < LABEL_STEP_MIN_PX) {
				step *= 2.0;
			}
			const double max_time = _x_to_time(size.x);
			for (double t = 0.0; t <= max_time; t += step) {
				const float x = _time_to_x(t);
				draw_line(Vector2(x, RULER_HEIGHT - 8.0f), Vector2(x, RULER_HEIGHT), Color(0.42f, 0.45f, 0.50f), 1.0f);
				draw_string(font, Vector2(x + 3.0f, RULER_HEIGHT - 9.0f), String::num(t, step < 1.0 ? 1 : 0), HORIZONTAL_ALIGNMENT_LEFT, -1.0f, font_size, Color(0.78f, 0.80f, 0.83f));
			}

			// Cabezal arrastrable.
			const float px = _time_to_x(time);
			draw_line(Vector2(px, 0.0f), Vector2(px, RULER_HEIGHT), Color(0.35f, 0.72f, 1.0f), 2.0f);
			draw_circle(Vector2(px, RULER_HEIGHT * 0.5f), 9.0f, Color(0.35f, 0.72f, 1.0f));
		} break;
		default:
			break;
	}
}

void ForgeHeadRuler::_bind_methods() {
	ADD_SIGNAL(MethodInfo("time_changed", PropertyInfo(Variant::FLOAT, "time")));
}
