/**************************************************************************/
/*  forge_timeline.cpp                                                    */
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

#include "forge_timeline.h"

#include "core/input/input_event.h"
#include "core/math/color.h"
#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "core/string/string_name.h"
#include "scene/main/node.h"
#include "scene/resources/font.h"

void ForgeTimeline::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_animation", "animation", "root"), &ForgeTimeline::set_animation);
	ClassDB::bind_method(D_METHOD("set_time", "time"), &ForgeTimeline::set_time);
	ClassDB::bind_method(D_METHOD("get_time"), &ForgeTimeline::get_time);
	ClassDB::bind_method(D_METHOD("set_length", "length"), &ForgeTimeline::set_length);
	ClassDB::bind_method(D_METHOD("set_pixels_per_second", "pps"), &ForgeTimeline::set_pixels_per_second);
	ClassDB::bind_method(D_METHOD("get_pixels_per_second"), &ForgeTimeline::get_pixels_per_second);
	ClassDB::bind_method(D_METHOD("refresh"), &ForgeTimeline::refresh);
	ClassDB::bind_method(D_METHOD("clear_selection"), &ForgeTimeline::clear_selection);
	ClassDB::bind_method(D_METHOD("set_insert_track", "track"), &ForgeTimeline::set_insert_track);
	ClassDB::bind_method(D_METHOD("get_insert_track"), &ForgeTimeline::get_insert_track);

	ADD_SIGNAL(MethodInfo("keyframe_selected", PropertyInfo(Variant::INT, "track"), PropertyInfo(Variant::INT, "key")));
	ADD_SIGNAL(MethodInfo("playhead_changed", PropertyInfo(Variant::FLOAT, "time")));
	ADD_SIGNAL(MethodInfo("insert_key_requested", PropertyInfo(Variant::INT, "track"), PropertyInfo(Variant::FLOAT, "time")));
}

ForgeTimeline::ForgeTimeline() {
	set_clip_contents(true);
	set_focus_mode(Control::FOCUS_ALL);
	connect("gui_input", callable_mp(this, &ForgeTimeline::_on_gui_input));
}

ForgeTimeline::~ForgeTimeline() {
}

void ForgeTimeline::set_insert_track(int p_track) {
	insert_track = p_track;
	queue_redraw();
}

void ForgeTimeline::_insert_keyframe() {
	if (animation.is_null()) {
		return;
	}

	int track = insert_track;
	if (track < 0) {
		track = selected_track;
	}
	if (track < 0 || track >= animation->get_track_count()) {
		return;
	}

	// Ask the host editor to apply the insertion: it knows how to route the
	// change through undo/redo and how to refresh the scene preview.
	emit_signal(SNAME("insert_key_requested"), track, time);
}

void ForgeTimeline::set_animation(const Ref<Animation> &p_animation, Node *p_root) {
	animation = p_animation;
	root = p_root;
	length = animation.is_valid() && animation->get_length() > 0.0 ? animation->get_length() : 1.0;
	time = 0.0;
	selected_track = -1;
	selected_key = -1;
	_build_rows();
	queue_redraw();
}

void ForgeTimeline::refresh() {
	_build_rows();
	queue_redraw();
}

void ForgeTimeline::set_time(double p_time) {
	time = CLAMP(p_time, 0.0, length);
	emit_signal(SNAME("playhead_changed"), time);
	queue_redraw();
}

void ForgeTimeline::set_length(double p_length) {
	length = MAX(p_length, 0.001);
	queue_redraw();
}

void ForgeTimeline::set_pixels_per_second(float p_pps) {
	pixels_per_second = CLAMP(p_pps, 5.0f, 2000.0f);
	queue_redraw();
}

void ForgeTimeline::set_row_height(float p_height) {
	row_height = CLAMP(p_height, 16.0f, 64.0f);
	queue_redraw();
}

void ForgeTimeline::set_name_width(float p_width) {
	name_width = CLAMP(p_width, 60.0f, 400.0f);
	queue_redraw();
}

void ForgeTimeline::clear_selection() {
	selected_track = -1;
	selected_key = -1;
	queue_redraw();
}

String ForgeTimeline::_kind_label(ChannelKind p_kind) {
	switch (p_kind) {
		case CHANNEL_POSITION:
			return "Position";
		case CHANNEL_ROTATION:
			return "Rotation";
		case CHANNEL_SCALE:
			return "Scale";
		case CHANNEL_BLEND_SHAPE:
			return "Blend Shape";
		case CHANNEL_VALUE:
		default:
			return "Value";
	}
}

ForgeTimeline::ChannelKind ForgeTimeline::_channel_kind(int p_track) const {
	if (animation.is_null() || p_track < 0 || p_track >= animation->get_track_count()) {
		return CHANNEL_VALUE;
	}
	switch (animation->track_get_type(p_track)) {
		case Animation::TYPE_POSITION_3D:
			return CHANNEL_POSITION;
		case Animation::TYPE_ROTATION_3D:
			return CHANNEL_ROTATION;
		case Animation::TYPE_SCALE_3D:
			return CHANNEL_SCALE;
		case Animation::TYPE_BLEND_SHAPE:
			return CHANNEL_BLEND_SHAPE;
		default:
			return CHANNEL_VALUE;
	}
}

String ForgeTimeline::_track_title(int p_track) const {
	if (animation.is_null() || p_track < 0 || p_track >= animation->get_track_count()) {
		return String();
	}
	NodePath path = animation->track_get_path(p_track);
	String title = path.get_name(path.get_name_count() - 1);
	if (title.is_empty()) {
		title = String(path);
	}
	ChannelKind kind = _channel_kind(p_track);
	if (kind != CHANNEL_VALUE && kind != CHANNEL_BLEND_SHAPE) {
		return title + " : " + _kind_label(kind);
	}
	return title;
}

void ForgeTimeline::_build_rows() {
	rows.clear();
	track_row.clear();
	track_channel.clear();

	if (animation.is_null()) {
		return;
	}

	// Group tracks by node path, keeping insertion order stable.
	HashMap<String, int> row_by_path;

	const int track_count = animation->get_track_count();
	for (int i = 0; i < track_count; i++) {
		NodePath path = animation->track_get_path(i);
		String key = String(path);
		int row_index = -1;

		if (row_by_path.has(key)) {
			row_index = row_by_path.get(key);
		} else {
			ObjectRow row;
			row.path = path;
			row.name = path.get_name(path.get_name_count() - 1);
			if (row.name.is_empty()) {
				row.name = key;
			}
			row.expanded = false;
			row_index = rows.size();
			rows.push_back(row);
			row_by_path.insert(key, row_index);
		}

		ObjectRow &row = rows.write[row_index];
		ChannelKind kind = _channel_kind(i);
		String label = _kind_label(kind);

		// Merge tracks of the same kind on the same object (e.g. several
		// position tracks) into a single expandable channel.
		int channel_index = -1;
		for (int c = 0; c < row.channels.size(); c++) {
			if (row.channels[c].kind == kind && row.channels[c].label == label) {
				channel_index = c;
				break;
			}
		}
		if (channel_index == -1) {
			Channel channel;
			channel.label = label;
			channel.kind = kind;
			channel_index = row.channels.size();
			row.channels.push_back(channel);
		}

		row.channels.write[channel_index].track_indices.push_back(i);
		track_row.insert(i, row_index);
		track_channel.insert(i, channel_index);
	}
}

float ForgeTimeline::_time_to_x(double p_time) const {
	return name_width + float(p_time) * pixels_per_second - scroll_offset;
}

double ForgeTimeline::_x_to_time(float p_x) const {
	return double(p_x - name_width + scroll_offset) / double(pixels_per_second);
}

int ForgeTimeline::_hit_row(float p_y, int &r_row, int &r_channel) const {
	r_row = -1;
	r_channel = -1;
	float y = ruler_height;
	for (int r = 0; r < rows.size(); r++) {
		const ObjectRow &row = rows[r];
		if (p_y >= y && p_y < y + row_height) {
			r_row = r;
			return r;
		}
		y += row_height;
		if (row.expanded) {
			for (int c = 0; c < row.channels.size(); c++) {
				if (p_y >= y && p_y < y + row_height) {
					r_row = r;
					r_channel = c;
					return r;
				}
				y += row_height;
			}
		}
	}
	return -1;
}

int ForgeTimeline::_row_at(float p_y) const {
	int row = -1;
	int channel = -1;
	_hit_row(p_y, row, channel);
	return row;
}

int ForgeTimeline::_channel_at(int p_row, float p_y) const {
	int row = -1;
	int channel = -1;
	_hit_row(p_y, row, channel);
	return (row == p_row) ? channel : -1;
}

int ForgeTimeline::_key_at(int p_track, float p_x) const {
	if (animation.is_null() || p_track < 0 || p_track >= animation->get_track_count()) {
		return -1;
	}
	const float tolerance = 6.0f;
	int best = -1;
	float best_distance = tolerance;
	const int key_count = animation->track_get_key_count(p_track);
	for (int k = 0; k < key_count; k++) {
		float x = _time_to_x(animation->track_get_key_time(p_track, k));
		float d = Math::abs(x - p_x);
		if (d < best_distance) {
			best_distance = d;
			best = k;
		}
	}
	return best;
}

void ForgeTimeline::_select_key(int p_track, int p_key) {
	selected_track = p_track;
	selected_key = p_key;
	emit_signal(SNAME("keyframe_selected"), p_track, p_key);
	queue_redraw();
}

void ForgeTimeline::_toggle_expanded(int p_row) {
	if (p_row < 0 || p_row >= rows.size()) {
		return;
	}
	ObjectRow &row = rows.write[p_row];
	if (row.channels.is_empty()) {
		return;
	}
	row.expanded = !row.expanded;
	queue_redraw();
}

void ForgeTimeline::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_DRAW: {
			_draw_timeline();
		} break;
		case NOTIFICATION_THEME_CHANGED: {
			queue_redraw();
		} break;
		default:
			break;
	}
}

void ForgeTimeline::_draw_key(float p_x, float p_center_y, bool p_selected, bool p_hovered) {
	const float s = 4.5f;
	Vector<Vector2> points;
	points.push_back(Vector2(p_x, p_center_y - s));
	points.push_back(Vector2(p_x + s, p_center_y));
	points.push_back(Vector2(p_x, p_center_y + s));
	points.push_back(Vector2(p_x - s, p_center_y));

	Color color = Color(1.0f, 0.65f, 0.15f);
	if (p_hovered) {
		color = Color(1.0f, 0.78f, 0.35f);
	}
	if (p_selected) {
		color = Color(1.0f, 0.85f, 0.55f);
	}
	draw_colored_polygon(points, color);
}

void ForgeTimeline::_draw_ruler(const Ref<Font> &p_font, int p_font_size) {
	const Color bg = Color(0.16f, 0.17f, 0.19f);
	const Color line = Color(0.28f, 0.30f, 0.33f);
	const Color text_color = Color(0.78f, 0.80f, 0.83f);

	draw_rect(Rect2(0.0f, 0.0f, get_size().x, ruler_height), bg, true);

	// Pick a step that keeps labels at least 48 px apart.
	double raw_step = 48.0 / double(pixels_per_second);
	double step = 0.1;
	while (step < raw_step) {
		step *= 2.0;
	}

	const double max_time = double(get_size().x - name_width + scroll_offset) / double(pixels_per_second);
	for (double t = 0.0; t <= max_time; t += step) {
		float x = _time_to_x(t);
		if (x < name_width) {
			continue;
		}
		draw_line(Vector2(x, ruler_height - 6.0f), Vector2(x, ruler_height), line, 1.0f);
		String label = String::num(t, step < 1.0 ? 1 : 0);
		draw_string(p_font, Vector2(x + 3.0f, ruler_height - 7.0f), label, HORIZONTAL_ALIGNMENT_LEFT, -1.0, p_font_size, text_color);
	}

	// Playhead.
	float px = _time_to_x(time);
	if (px >= name_width - 1.0f) {
		draw_line(Vector2(px, ruler_height), Vector2(px, get_size().y), Color(0.35f, 0.72f, 1.0f), 2.0f);
		Vector<Vector2> playhead_tri;
		playhead_tri.push_back(Vector2(px - 5.0f, ruler_height));
		playhead_tri.push_back(Vector2(px + 5.0f, ruler_height));
		playhead_tri.push_back(Vector2(px, ruler_height + 7.0f));
		draw_colored_polygon(playhead_tri, Color(0.35f, 0.72f, 1.0f));
	}

	// Name column background.
	draw_rect(Rect2(0.0f, 0.0f, name_width, get_size().y), Color(0.13f, 0.14f, 0.16f), true);
	draw_line(Vector2(name_width, 0.0f), Vector2(name_width, get_size().y), Color(0.24f, 0.26f, 0.29f), 1.0f);
}

void ForgeTimeline::_draw_row(const Ref<Font> &p_font, int p_font_size, int p_row_index, float p_y) {
	const ObjectRow &row = rows[p_row_index];
	const bool is_object_row = true;
	const Color bg = Color(0.18f, 0.19f, 0.21f);
	const Color channel_bg = Color(0.15f, 0.16f, 0.18f);
	const Color text_color = Color(0.86f, 0.88f, 0.90f);

	draw_rect(Rect2(0.0f, p_y, get_size().x, row_height), is_object_row ? bg : channel_bg, true);
	draw_line(Vector2(0.0f, p_y + row_height), Vector2(get_size().x, p_y + row_height), Color(0.22f, 0.23f, 0.25f), 1.0f);

	// Expand arrow for object rows that have channels.
	if (!row.channels.is_empty()) {
		float ax = 10.0f;
		float ay = p_y + row_height * 0.5f;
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

	String label = row.name;
	if (!row.channels.is_empty() && row.channels.size() == 1) {
		label = row.name + "  (" + row.channels[0].label + ")";
	} else if (!row.channels.is_empty()) {
		label = row.name + "  (" + itos(row.channels.size()) + ")";
	}
	draw_string(p_font, Vector2(22.0f, p_y + row_height - 7.0f), label, HORIZONTAL_ALIGNMENT_LEFT, name_width - 26.0f, p_font_size, text_color);
}

void ForgeTimeline::_draw_timeline() {
	const Ref<Font> font = get_theme_default_font();
	const int font_size = get_theme_default_font_size();

	_draw_ruler(font, font_size);

	float y = ruler_height;
	for (int r = 0; r < rows.size(); r++) {
		const ObjectRow &row = rows[r];
		_draw_row(font, font_size, r, y);
		y += row_height;

		if (row.expanded) {
			for (int c = 0; c < row.channels.size(); c++) {
				const Channel &channel = row.channels[c];
				const Color bg = Color(0.15f, 0.16f, 0.18f);
				draw_rect(Rect2(0.0f, y, get_size().x, row_height), bg, true);
				draw_line(Vector2(0.0f, y + row_height), Vector2(get_size().x, y + row_height), Color(0.20f, 0.21f, 0.23f), 1.0f);
				draw_string(font, Vector2(30.0f, y + row_height - 7.0f), "    " + channel.label, HORIZONTAL_ALIGNMENT_LEFT, name_width - 34.0f, font_size, Color(0.72f, 0.75f, 0.78f));

				for (int t = 0; t < channel.track_indices.size(); t++) {
					const int track = channel.track_indices[t];
					const int key_count = animation->track_get_key_count(track);
					for (int k = 0; k < key_count; k++) {
						float x = _time_to_x(animation->track_get_key_time(track, k));
						if (x < name_width - 8.0f || x > get_size().x + 8.0f) {
							continue;
						}
						_draw_key(x, y + row_height * 0.5f, selected_track == track && selected_key == k, hover_track == track && hover_key == k);
					}
				}
				y += row_height;
			}
		}
	}

	// Name column separator drawn last so it stays crisp.
	draw_line(Vector2(name_width, 0.0f), Vector2(name_width, get_size().y), Color(0.24f, 0.26f, 0.29f), 1.0f);
}

void ForgeTimeline::_on_gui_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mb = p_event;
	if (mb.is_valid()) {
		const Vector2 pos = mb->get_position();
		const MouseButton button = mb->get_button_index();

		if (button == MouseButton::WHEEL_UP || button == MouseButton::WHEEL_DOWN) {
			const double anchor = _x_to_time(pos.x);
			const float factor = button == MouseButton::WHEEL_UP ? 1.15f : 1.0f / 1.15f;
			pixels_per_second = CLAMP(pixels_per_second * factor, 5.0f, 2000.0f);
			scroll_offset = float(name_width + anchor * pixels_per_second - pos.x);
			queue_redraw();
			accept_event();
			return;
		}

		if (button == MouseButton::RIGHT || button == MouseButton::MIDDLE) {
			if (mb->is_pressed()) {
				dragging_scroll = true;
				drag_origin_x = pos.x;
				scroll_origin = scroll_offset;
			} else {
				dragging_scroll = false;
			}
			accept_event();
			return;
		}

		if (button == MouseButton::LEFT) {
			if (mb->is_pressed()) {
				if (pos.y <= ruler_height) {
					dragging_playhead = true;
					set_time(_x_to_time(pos.x));
				} else {
					int row = -1;
					int channel = -1;
					_hit_row(pos.y, row, channel);
					if (row >= 0 && channel == -1 && pos.x < name_width) {
						_toggle_expanded(row);
					} else if (row >= 0 && channel >= 0) {
						const ObjectRow &r = rows[row];
						const Channel &ch = r.channels[channel];
						for (int t = 0; t < ch.track_indices.size(); t++) {
							const int track = ch.track_indices[t];
							const int key = _key_at(track, pos.x);
							if (key >= 0) {
								_select_key(track, key);
								break;
							}
						}
					}
				}
			} else {
				dragging_playhead = false;
			}
			accept_event();
			return;
		}
	}

	const Ref<InputEventMouseMotion> mm = p_event;
	if (mm.is_valid()) {
		const Vector2 pos = mm->get_position();
		if (dragging_playhead) {
			set_time(_x_to_time(pos.x));
			accept_event();
			return;
		}
		if (dragging_scroll) {
			scroll_offset = scroll_origin - (pos.x - drag_origin_x);
			queue_redraw();
			accept_event();
			return;
		}

		int new_hover_track = -1;
		int new_hover_key = -1;
		if (pos.y > ruler_height && pos.x > name_width) {
			int row = -1;
			int channel = -1;
			_hit_row(pos.y, row, channel);
			if (row >= 0 && channel >= 0) {
				const Channel &ch = rows[row].channels[channel];
				for (int t = 0; t < ch.track_indices.size(); t++) {
					const int track = ch.track_indices[t];
					const int key = _key_at(track, pos.x);
					if (key >= 0) {
						new_hover_track = track;
						new_hover_key = key;
						break;
					}
				}
			}
		}
		if (new_hover_track != hover_track || new_hover_key != hover_key) {
			hover_track = new_hover_track;
			hover_key = new_hover_key;
			queue_redraw();
		}
		accept_event();
		return;
	}

	const Ref<InputEventScreenTouch> st = p_event;
	if (st.is_valid()) {
		const Vector2 pos = st->get_position();
		if (st->is_pressed()) {
			if (pos.y <= ruler_height) {
				dragging_playhead = true;
				set_time(_x_to_time(pos.x));
			} else {
				int row = -1;
				int channel = -1;
				_hit_row(pos.y, row, channel);
				if (row >= 0 && channel == -1 && pos.x < name_width) {
					_toggle_expanded(row);
				} else if (row >= 0 && channel >= 0) {
					const Channel &ch = rows[row].channels[channel];
					for (int t = 0; t < ch.track_indices.size(); t++) {
						const int track = ch.track_indices[t];
						const int key = _key_at(track, pos.x);
						if (key >= 0) {
							_select_key(track, key);
							break;
						}
					}
				} else {
					dragging_scroll = true;
					drag_origin_x = pos.x;
					scroll_origin = scroll_offset;
				}
			}
		} else {
			dragging_playhead = false;
			dragging_scroll = false;
		}
		accept_event();
		return;
	}

	const Ref<InputEventScreenDrag> sd = p_event;
	if (sd.is_valid()) {
		const Vector2 pos = sd->get_position();
		if (dragging_playhead) {
			set_time(_x_to_time(pos.x));
		} else if (dragging_scroll) {
			scroll_offset = scroll_origin - (pos.x - drag_origin_x);
			queue_redraw();
		}
		accept_event();
	}
}
