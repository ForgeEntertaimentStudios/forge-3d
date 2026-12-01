/**************************************************************************/
/*  forge_keyframe_area.cpp                                               */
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

#include "forge_keyframe_area.h"

#include "core/math/math_funcs.h"
#include "core/string/ustring.h"
#include "scene/resources/animation.h"

ForgeKeyframeArea::ForgeKeyframeArea() {
	set_clip_contents(true);
	set_focus_mode(Control::FOCUS_NONE);
}

float ForgeKeyframeArea::_time_to_x(double p_time) const {
	return float(p_time) * pixels_per_second - scroll_offset;
}

void ForgeKeyframeArea::set_animation(const Ref<Animation> &p_animation) {
	animation = p_animation;
	refresh();
}

void ForgeKeyframeArea::set_visible_tracks(const Vector<int> &p_tracks) {
	visible_rows = p_tracks;
	queue_redraw();
}

void ForgeKeyframeArea::set_length(double p_length) {
	length = MAX(p_length, 0.001);
	queue_redraw();
}

void ForgeKeyframeArea::set_pixels_per_second(float p_pps) {
	pixels_per_second = CLAMP(p_pps, 5.0f, 2000.0f);
	queue_redraw();
}

void ForgeKeyframeArea::set_scroll_offset(float p_offset) {
	scroll_offset = MAX(p_offset, 0.0f);
	queue_redraw();
}

void ForgeKeyframeArea::set_row_height(float p_height) {
	row_height = MAX(p_height, 20.0f);
	queue_redraw();
}

void ForgeKeyframeArea::refresh() {
	queue_redraw();
}

void ForgeKeyframeArea::gui_input(const Ref<InputEvent> &p_event) {
	// Dos dedos: pellizco para zoom + desplazamiento conjunto.
	Ref<InputEventScreenDrag> sd = p_event;
	if (sd.is_valid()) {
		if (two_finger_gesture) {
			// Zoom: la distancia entre los dos toques controla píxeles/segundo.
			Vector2 other = (sd->get_index() == touch_a.y) ? touch_b : touch_a;
			// touch_a.x es índice del toque A, touch_b.x el del B no: guardamos posiciones.
			// (Se actualizan abajo en el bloque de arrastre.)
		}
	}

	Ref<InputEventScreenTouch> st = p_event;
	if (st.is_valid()) {
		if (st->is_pressed()) {
			if (touch_a.x < 0.0f) {
				touch_a = Vector2(st->get_position().x, st->get_index());
			} else if (touch_b.x < 0.0f) {
				touch_b = Vector2(st->get_position().x, st->get_index());
				// Segundo dedo: inicia el gesto de zoom.
				two_finger_gesture = true;
				one_finger_scroll = false;
				pinch_origin_dist = Math::abs(touch_b.x - touch_a.x);
				pinch_origin_pps = pixels_per_second;
				pinch_origin_scroll = scroll_offset;
				pinch_origin_dist = MAX(pinch_origin_dist, 1.0f);
			}
		} else {
			// Dedo levantado.
			if (st->get_index() == touch_a.y) {
				touch_a = touch_b;
				touch_b = Vector2(-1, -1);
				two_finger_gesture = false;
			} else if (st->get_index() == touch_b.y) {
				touch_b = Vector2(-1, -1);
				two_finger_gesture = false;
			}
			if (touch_a.x < 0.0f && touch_b.x < 0.0f) {
				touch_a = Vector2(-1, -1);
				one_finger_scroll = false;
			}
		}
		accept_event();
		return;
	}

	// Un dedo: desplazamiento horizontal.
	if (!two_finger_gesture) {
		Ref<InputEventScreenDrag> drag1 = p_event;
		if (drag1.is_valid()) {
			if (!one_finger_scroll && touch_a.y == drag1->get_index()) {
				one_finger_scroll = true;
				drag_origin_x = drag1->get_position().x;
				scroll_origin = scroll_offset;
			}
			if (one_finger_scroll && touch_a.y == drag1->get_index()) {
				scroll_offset = scroll_origin - (drag1->get_position().x - drag_origin_x);
				queue_redraw();
				emit_signal(SNAME("view_changed"), pixels_per_second, scroll_offset);
			}
			accept_event();
			return;
		}
	}

	// Ratón: rueda = zoom, botón central/derecho = desplazar.
	Ref<InputEventMouseButton> mb = p_event;
	if (mb.is_valid()) {
		if (mb->get_button_index() == MouseButton::WHEEL_UP || mb->get_button_index() == MouseButton::WHEEL_DOWN) {
			const float factor = mb->get_button_index() == MouseButton::WHEEL_UP ? 1.15f : 1.0f / 1.15f;
			pixels_per_second = CLAMP(pixels_per_second * factor, 5.0f, 2000.0f);
			queue_redraw();
			emit_signal(SNAME("view_changed"), pixels_per_second, scroll_offset);
			accept_event();
		}
	}

	Ref<InputEventMouseMotion> mm = p_event;
	if (mm.is_valid() && mm->get_button_mask().has_flag(MouseButtonMask::MIDDLE)) {
		if (!one_finger_scroll) {
			one_finger_scroll = true;
			drag_origin_x = mm->get_position().x;
			scroll_origin = scroll_offset;
		}
		scroll_offset = scroll_origin - (mm->get_position().x - drag_origin_x);
		queue_redraw();
		emit_signal(SNAME("view_changed"), pixels_per_second, scroll_offset);
		accept_event();
	}
}

void ForgeKeyframeArea::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_DRAW: {
			draw_rect(Rect2(Point2(), get_size()), Color(0.15f, 0.16f, 0.18f), true);
			if (animation.is_null()) {
				return;
			}

			float y = 0.0f;
			for (int r = 0; r < visible_rows.size(); r++) {
				const int track = visible_rows[r];
				if (track < 0 || track >= animation->get_track_count()) {
					continue;
				}
				draw_line(Vector2(0.0f, y + row_height), Vector2(get_size().x, y + row_height), Color(0.20f, 0.21f, 0.23f), 1.0f);

				const int key_count = animation->track_get_key_count(track);
				for (int k = 0; k < key_count; k++) {
					const float x = _time_to_x(animation->track_get_key_time(track, k));
					if (x < -8.0f || x > get_size().x + 8.0f) {
						continue;
					}
					const float cy = y + row_height * 0.5f;
					const float s = 4.5f;
					Vector<Vector2> diamond;
					diamond.push_back(Vector2(x, cy - s));
					diamond.push_back(Vector2(x + s, cy));
					diamond.push_back(Vector2(x, cy + s));
					diamond.push_back(Vector2(x - s, cy));
					draw_colored_polygon(diamond, Color(1.0f, 0.65f, 0.15f));
				}
				y += row_height;
			}
		} break;
		default:
			break;
	}
}

void ForgeKeyframeArea::_bind_methods() {
	ADD_SIGNAL(MethodInfo("view_changed", PropertyInfo(Variant::FLOAT, "pixels_per_second"), PropertyInfo(Variant::FLOAT, "scroll_offset")));
}
