/**************************************************************************/
/*  forge_tl_track_list.cpp                                               */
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

#include "forge_tl_track_list.h"

#include "core/string/node_path.h"
#include "core/string/ustring.h"
#include "core/templates/hash_map.h"
#include "scene/resources/animation.h"

ForgeTLTrackList::ForgeTLTrackList() {
	set_clip_contents(true);
	set_focus_mode(Control::FOCUS_NONE);
}

void ForgeTLTrackList::set_animation(const Ref<Animation> &p_animation) {
	animation = p_animation;
	_rebuild();
}

void ForgeTLTrackList::set_row_height(float p_height) {
	row_height = MAX(p_height, 20.0f);
	queue_redraw();
}

void ForgeTLTrackList::refresh() {
	_rebuild();
}

void ForgeTLTrackList::_rebuild() {
	rows.clear();
	flat_tracks.clear();
	if (animation.is_null()) {
		queue_redraw();
		emit_signal(SNAME("tracks_changed"));
		return;
	}

	HashMap<String, int> row_by_path;
	const int count = animation->get_track_count();
	for (int i = 0; i < count; i++) {
		const NodePath path = animation->track_get_path(i);
		const String key = String(path);
		int idx = -1;
		if (row_by_path.has(key)) {
			idx = row_by_path.get(key);
		} else {
			Row row;
			row.path = path;
			row.name = path.get_name(path.get_name_count() - 1);
			if (row.name.is_empty()) {
				row.name = key;
			}
			row.expanded = true;
			idx = rows.size();
			rows.push_back(row);
			row_by_path.insert(key, idx);
		}

		String label;
		switch (animation->track_get_type(i)) {
			case Animation::TYPE_POSITION_3D: label = TTR("Posición"); break;
			case Animation::TYPE_ROTATION_3D: label = TTR("Rotación"); break;
			case Animation::TYPE_SCALE_3D: label = TTR("Escala"); break;
			case Animation::TYPE_BLEND_SHAPE: label = TTR("Forma de mezcla"); break;
			default: label = TTR("Valor"); break;
		}

		Channel ch;
		ch.label = label;
		ch.track = i;
		rows.write[idx].channels.push_back(ch);
	}

	// Aplanar según expandido.
	for (const Row &row : rows) {
		if (row.expanded) {
			for (const Channel &ch : row.channels) {
				flat_tracks.push_back(ch.track);
			}
		}
	}
	queue_redraw();
	emit_signal(SNAME("tracks_changed"));
}

int ForgeTLTrackList::_hit(float p_y, int &r_channel) const {
	r_channel = -1;
	float y = 0.0f;
	for (int r = 0; r < rows.size(); r++) {
		const Row &row = rows[r];
		if (p_y >= y && p_y < y + row_height) {
			return r;
		}
		y += row_height;
		if (row.expanded) {
			for (int c = 0; c < row.channels.size(); c++) {
				if (p_y >= y && p_y < y + row_height) {
					r_channel = c;
					return r;
				}
				y += row_height;
			}
		}
	}
	return -1;
}

void ForgeTLTrackList::gui_input(const Ref<InputEvent> &p_event) {
	Ref<InputEventMouseButton> mb = p_event;
	if (mb.is_valid() && mb->is_pressed() && mb->get_button_index() == MouseButton::LEFT) {
		int ch = -1;
		const int row = _hit(mb->get_position().y, ch);
		if (row >= 0 && ch < 0 && !rows[row].channels.is_empty()) {
			rows.write[row].expanded = !rows[row].expanded;
			_rebuild();
		}
		accept_event();
		return;
	}
	Ref<InputEventScreenTouch> st = p_event;
	if (st.is_valid() && st->is_pressed()) {
		int ch = -1;
		const int row = _hit(st->get_position().y, ch);
		if (row >= 0 && ch < 0 && !rows[row].channels.is_empty()) {
			rows.write[row].expanded = !rows[row].expanded;
			_rebuild();
		}
		accept_event();
	}
}

void ForgeTLTrackList::_notification(int p_what) {
	if (p_what != NOTIFICATION_DRAW) {
		return;
	}
	const Ref<Font> font = get_theme_default_font();
	const int fs = get_theme_default_font_size();

	draw_rect(Rect2(Point2(), get_size()), Color(0.13f, 0.14f, 0.16f), true);

	float y = 0.0f;
	for (int r = 0; r < rows.size(); r++) {
		const Row &row = rows[r];
		draw_rect(Rect2(0.0f, y, get_size().x, row_height), Color(0.18f, 0.19f, 0.21f), true);
		draw_line(Vector2(0.0f, y + row_height), Vector2(get_size().x, y + row_height), Color(0.22f, 0.23f, 0.25f), 1.0f);

		if (!row.channels.is_empty()) {
			const float ax = 11.0f;
			const float ay = y + row_height * 0.5f;
			Vector<Vector2> arrow;
			if (row.expanded) {
				arrow.push_back(Vector2(ax - 4.0f, ay - 2.0f));
				arrow.push_back(Vector2(ax + 4.0f, ay - 2.0f));
				arrow.push_back(Vector2(ax, ay + 3.0f));
			} else {
				arrow.push_back(Vector2(ax - 2.0f, ay - 4.0f));
				arrow.push_back(Vector2(ax - 2.0f, ay + 4.0f));
				arrow.push_back(Vector2(ax + 3.0f, ay));
			}
			draw_colored_polygon(arrow, Color(0.62f, 0.72f, 0.85f));
		}

		draw_string(font, Vector2(23.0f, y + row_height - 8.0f), row.name, HORIZONTAL_ALIGNMENT_LEFT, get_size().x - 27.0f, fs, Color(0.87f, 0.89f, 0.91f));
		y += row_height;

		if (row.expanded) {
			for (const Channel &ch : row.channels) {
				draw_rect(Rect2(0.0f, y, get_size().x, row_height), Color(0.15f, 0.16f, 0.18f), true);
				draw_string(font, Vector2(38.0f, y + row_height - 8.0f), ch.label, HORIZONTAL_ALIGNMENT_LEFT, get_size().x - 42.0f, fs, Color(0.70f, 0.73f, 0.77f));
				y += row_height;
			}
		}
	}
}

void ForgeTLTrackList::_bind_methods() {
	ADD_SIGNAL(MethodInfo("tracks_changed"));
}
