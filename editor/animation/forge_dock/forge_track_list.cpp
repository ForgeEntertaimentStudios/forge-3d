/**************************************************************************/
/*  forge_track_list.cpp                                                  */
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

#include "forge_track_list.h"

#include "core/string/node_path.h"
#include "core/string/ustring.h"
#include "core/templates/hash_map.h"
#include "scene/resources/animation.h"

ForgeTrackList::ForgeTrackList() {
	set_clip_contents(true);
	set_focus_mode(Control::FOCUS_NONE);
}

void ForgeTrackList::set_animation(const Ref<Animation> &p_animation) {
	animation = p_animation;
	refresh();
}

void ForgeTrackList::set_row_height(float p_height) {
	row_height = MAX(p_height, 20.0f);
	queue_redraw();
}

void ForgeTrackList::refresh() {
	rows.clear();
	if (animation.is_null()) {
		queue_redraw();
		return;
	}

	HashMap<String, int> row_by_path;
	const int track_count = animation->get_track_count();
	for (int i = 0; i < track_count; i++) {
		const NodePath path = animation->track_get_path(i);
		const String key = String(path);
		int row_index = -1;
		if (row_by_path.has(key)) {
			row_index = row_by_path.get(key);
		} else {
			Row row;
			row.path = path;
			row.name = path.get_name(path.get_name_count() - 1);
			if (row.name.is_empty()) {
				row.name = key;
			}
			row.expanded = true;
			row_index = rows.size();
			rows.push_back(row);
			row_by_path.insert(key, row_index);
		}

		String label;
		switch (animation->track_get_type(i)) {
			case Animation::TYPE_POSITION_3D:
				label = TTR("Posición");
				break;
			case Animation::TYPE_ROTATION_3D:
				label = TTR("Rotación");
				break;
			case Animation::TYPE_SCALE_3D:
				label = TTR("Escala");
				break;
			case Animation::TYPE_BLEND_SHAPE:
				label = TTR("Forma de mezcla");
				break;
			default:
				label = TTR("Valor");
				break;
		}

		Channel channel;
		channel.label = label;
		channel.track = i;
		rows.write[row_index].channels.push_back(channel);
	}
	queue_redraw();
}

int ForgeTrackList::_row_at(float p_y) const {
	float y = 0.0f;
	for (int r = 0; r < rows.size(); r++) {
		if (p_y >= y && p_y < y + row_height) {
			return r;
		}
		y += row_height;
		const Row &row = rows[r];
		if (row.expanded) {
			y += row.channels.size() * row_height;
		}
	}
	return -1;
}

void ForgeTrackList::gui_input(const Ref<InputEvent> &p_event) {
	Ref<InputEventMouseButton> mb = p_event;
	if (mb.is_valid() && mb->is_pressed() && mb->get_button_index() == MouseButton::LEFT) {
		const int row = _row_at(mb->get_position().y);
		if (row >= 0 && !rows[row].channels.is_empty()) {
			rows.write[row].expanded = !rows[row].expanded;
			emit_signal(SNAME("row_toggled"), row);
			queue_redraw();
		}
		accept_event();
		return;
	}

	Ref<InputEventScreenTouch> st = p_event;
	if (st.is_valid() && st->is_pressed()) {
		const int row = _row_at(st->get_position().y);
		if (row >= 0 && !rows[row].channels.is_empty()) {
			rows.write[row].expanded = !rows[row].expanded;
			emit_signal(SNAME("row_toggled"), row);
			queue_redraw();
		}
		accept_event();
	}
}

void ForgeTrackList::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_DRAW: {
			const Ref<Font> font = get_theme_default_font();
			const int font_size = get_theme_default_font_size();

			draw_rect(Rect2(Point2(), get_size()), Color(0.13f, 0.14f, 0.16f), true);

			float y = 0.0f;
			for (int r = 0; r < rows.size(); r++) {
				const Row &row = rows[r];
				const Color bg = selected_row == r ? Color(0.22f, 0.26f, 0.33f) : Color(0.18f, 0.19f, 0.21f);
				draw_rect(Rect2(0.0f, y, get_size().x, row_height), bg, true);

				// Flecha de expandir/colapsar.
				if (!row.channels.is_empty()) {
					const float ax = 10.0f;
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

				draw_string(font, Vector2(22.0f, y + row_height - 8.0f), row.name, HORIZONTAL_ALIGNMENT_LEFT, get_size().x - 26.0f, font_size, Color(0.86f, 0.88f, 0.90f));
				y += row_height;

				if (row.expanded) {
					for (const Channel &channel : row.channels) {
						draw_string(font, Vector2(38.0f, y + row_height - 8.0f), channel.label, HORIZONTAL_ALIGNMENT_LEFT, get_size().x - 42.0f, font_size, Color(0.72f, 0.75f, 0.78f));
						y += row_height;
					}
				}
			}
		} break;
		default:
			break;
	}
}

void ForgeTrackList::_bind_methods() {
	ADD_SIGNAL(MethodInfo("row_toggled", PropertyInfo(Variant::INT, "row")));
}
