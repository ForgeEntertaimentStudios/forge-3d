/**************************************************************************/
/*  forge_timeline.h                                                      */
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

#pragma once

#include "scene/gui/control.h"
#include "scene/resources/animation.h"

class Node;

/**
 * ForgeTimeline
 *
 * Professional animation timeline designed for touch screens:
 *  - One main row per object (node).
 *  - Position / Rotation / Scale are expandable sub-channels, collapsed by
 *    default so the timeline stays compact.
 *  - Keyframes are drawn as diamonds on the row they belong to.
 *  - Horizontal zoom and scroll, playhead scrubbing and keyframe selection.
 *
 * This control is self-contained on purpose: it reads an Animation resource
 * and never modifies the scene tree, so it can be embedded in the editor
 * without touching the existing AnimationTrackEditor.
 */
class ForgeTimeline : public Control {
	GDCLASS(ForgeTimeline, Control);

public:
	enum ChannelKind {
		CHANNEL_POSITION = 0,
		CHANNEL_ROTATION,
		CHANNEL_SCALE,
		CHANNEL_VALUE,
		CHANNEL_BLEND_SHAPE,
	};

	struct Channel {
		String label;
		ChannelKind kind = CHANNEL_VALUE;
		Vector<int> track_indices;
	};

	struct ObjectRow {
		String name;
		NodePath path;
		Vector<Channel> channels;
		bool expanded = false;
	};

private:
	Ref<Animation> animation;
	Node *root = nullptr;

	Vector<ObjectRow> rows;
	// Flat lookup used for hit testing: row index + channel index per track.
	HashMap<int, int> track_row;
	HashMap<int, int> track_channel;

	double time = 0.0;
	double length = 1.0;
	float pixels_per_second = 90.0f;
	float scroll_offset = 0.0f;
	float row_height = 24.0f;
	float name_width = 150.0f;
	float ruler_height = 18.0f;

	int selected_track = -1;
	int selected_key = -1;
	int hover_track = -1;
	int hover_key = -1;
	int insert_track = -1;

	bool dragging_playhead = false;
	bool dragging_scroll = false;
	float drag_origin_x = 0.0f;
	float scroll_origin = 0.0f;

	void _build_rows();
	void _on_gui_input(const Ref<InputEvent> &p_event);
	void _draw_timeline();
	void _draw_ruler(const Ref<Font> &p_font, int p_font_size);
	void _draw_row(const Ref<Font> &p_font, int p_font_size, int p_row_index, float p_y);
	void _draw_key(float p_x, float p_center_y, bool p_selected, bool p_hovered);

	float _time_to_x(double p_time) const;
	double _x_to_time(float p_x) const;
	int _row_at(float p_y) const;
	int _channel_at(int p_row, float p_y) const;
	int _hit_row(float p_y, int &r_row, int &r_channel) const;
	int _key_at(int p_track, float p_x) const;
	String _track_title(int p_track) const;
	ChannelKind _channel_kind(int p_track) const;
	static String _kind_label(ChannelKind p_kind);

	void _select_key(int p_track, int p_key);
	void _toggle_expanded(int p_row);

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	ForgeTimeline();
	~ForgeTimeline();

	void set_animation(const Ref<Animation> &p_animation, Node *p_root);
	const Ref<Animation> &get_animation() const { return animation; }

	void set_time(double p_time);
	double get_time() const { return time; }

	void set_length(double p_length);
	double get_length() const { return length; }

	void set_pixels_per_second(float p_pps);
	float get_pixels_per_second() const { return pixels_per_second; }

	void set_row_height(float p_height);
	void set_name_width(float p_width);

	int get_selected_track() const { return selected_track; }
	int get_selected_key() const { return selected_key; }

	// Track that will receive the next inserted keyframe. When negative the
	// currently selected track is used instead.
	void set_insert_track(int p_track);
	int get_insert_track() const { return insert_track; }

	void clear_selection();

	// Inserts a keyframe on the selected track at the current playhead time.
	// Emits `insert_key_requested` so the host editor can apply the change
	// through its own undo/redo aware code path.
	void _insert_keyframe();

	// Rebuilds the grouped rows from the current animation.
	void refresh();
};

// Signals (registered in _bind_methods, emitted with emit_signal).
	void keyframe_selected(int track, int key);
	void playhead_changed(double time);
	void insert_key_requested(int track, double time);
