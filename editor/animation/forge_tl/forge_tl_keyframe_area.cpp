/**************************************************************************/
/*  forge_tl_keyframe_area.cpp                                            */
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

#include "forge_tl_keyframe_area.h"

#include "core/math/math_funcs.h"
#include "core/string/ustring.h"
#include "scene/resources/animation.h"

ForgeTLKeyframes::ForgeTLKeyframes() {
	set_clip_contents(true);
	set_focus_mode(Control::FOCUS_NONE);
}

float ForgeTLKeyframes::_time_to_x(double p_time) const {
	return float(p_time) * pixels_per_second - scroll_offset;
}

void ForgeTLKeyframes::set_animation(const Ref<Animation> &p_animation) {
	animation = p_animation;
	refresh();
}

void ForgeTLKeyframes::set_tracks(const Vector<int> &p_tracks) {
	tracks = p_tracks;
	queue_redraw();
}

void ForgeTLKeyframes::set_length(double p_length) {
	length = MAX(p_length, 0.001);
	queue_redraw();
}

void ForgeTLKeyframes::set_pixels_per_second(float p_pps) {
	pixels_per_second = CLAMP(p_pps, 5.0f, 4000.0f);
	queue_redraw();
}

void ForgeTLKeyframes::set_scroll_offset(float p_offset) {
	scroll_offset = MAX(p_offset, 0.0f);
	queue_redraw();
}

void ForgeTLKeyframes::set_row_height(float p_height) {
	row_height = MAX(p_height, 20.0f);
	queue_redraw();
}

void ForgeTLKeyframes::refresh() {
	queue_redraw();
}

void ForgeTLKeyframes::gui_input(const Ref<InputEvent> &p_event) {
	Ref<InputEventScreenTouch> st = p_event;
	if (st.is_valid()) {
		if (st->is_pressed()) {
			if (ta.x < 0.0f) {
				ta = Vector2(st->get_position().x, st->get_index());
				one_scroll = true;
				drag_x0 = st->get_position().x;
				scroll0 = scroll_offset;
			} else if (tb.x < 0.0f) {
				tb = Vector2(st->get_position().x, st->get_index());
				two_finger = true;
				one_scroll = false;
				pinch_dist = MAX(Math::abs(tb.x - ta.x), 1.0f);
				pinch_pps = pixels_per_second;
			}
		} else {
			if (st->get_index() == ta.y) {
				ta = tb;
				tb = Vector2(-1, -1);
				two_finger = false;
				one_scroll = ta.x >= 0.0f;
				if (one_scroll) {
					drag_x0 = ta.x;
					scroll0 = scroll_offset;
				}
			} else if (st->get_index() == tb.y) {
				tb = Vector2(-1, -1);
				two_finger = false;
			}
		}
		accept_event();
		return;
	}

	Ref<InputEventScreenDrag> sd = p_event;
	if (sd.is_valid()) {
		if (two_finger) {
			if (sd->get_index() == ta.y) {
				ta.x = sd->get_position().x;
			} else if (sd->get_index() == tb.y) {
				tb.x = sd->get_position().x;
			}
			const float dist = MAX(Math::abs(tb.x - ta.x), 1.0f);
			pixels_per_second = CLAMP(pinch_pps * (dist / pinch_dist), 5.0f, 4000.0f);
			scroll_offset = MAX(scroll0 - (ta.x - drag_x0), 0.0f);
			queue_redraw();
			emit_signal(SNAME("view_changed"), pixels_per_second, scroll_offset);
		} else if (one_scroll && sd->get_index() == ta.y) {
			scroll_offset = MAX(scroll0 - (sd->get_position().x - drag_x0), 0.0f);
			queue_redraw();
			emit_signal(SNAME("view_changed"), pixels_per_second, scroll_offset);
		}
		accept_event();
		return;
	}

	Ref<InputEventMouseButton> mb = p_event;
	if (mb.is_valid()) {
		if (mb->get_button_index() == MouseButton::WHEEL_UP || mb->get_button_index() == MouseButton::WHEEL_DOWN) {
			const float factor = mb->get_button_index() == MouseButton::WHEEL_UP ? 1.15f : 1.0f / 1.15f;
			pixels_per_second = CLAMP(pixels_per_second * factor, 5.0f, 4000.0f);
			queue_redraw();
			emit_signal(SNAME("view_changed"), pixels_per_second, scroll_offset);
			accept_event();
		}
	}
}

void ForgeTLKeyframes::_notification(int p_what) {
	if (p_what != NOTIFICATION_DRAW) {
		return;
	}
	draw_rect(Rect2(Point2(), get_size()), Color(0.15f, 0.16f, 0.18f), true);
	if (animation.is_null()) {
		return;
	}

	float y = 0.0f;
	for (int r = 0; r < tracks.size(); r++) {
		const int track = tracks[r];
		if (track < 0 || track >= animation->get_track_count()) {
			continue;
		}
		draw_line(Vector2(0.0f, y + row_height), Vector2(get_size().x, y + row_height), Color(0.20f, 0.21f, 0.23f), 1.0f);

		const int key_count = animation->track_get_key_count(track);
		for (int k = 0; k < key_count; k++) {
			const float x = _time_to_x(animation->track_get_key_time(track, k));
			if (x < -10.0f || x > get_size().x + 10.0f) {
				continue;
			}
			const float cy = y + row_height * 0.5f;
			const float s = 5.0f;
			Vector<Vector2> d;
			d.push_back(Vector2(x, cy - s));
			d.push_back(Vector2(x + s, cy));
			d.push_back(Vector2(x, cy + s));
			d.push_back(Vector2(x - s, cy));
			draw_colored_polygon(d, Color(1.0f, 0.62f, 0.12f));
		}
		y += row_height;
	}
}

void ForgeTLKeyframes::_bind_methods() {
	ADD_SIGNAL(MethodInfo("view_changed", PropertyInfo(Variant::FLOAT, "pixels_per_second"), PropertyInfo(Variant::FLOAT, "scroll_offset")));
}
