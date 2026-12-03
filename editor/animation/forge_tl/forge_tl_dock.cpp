/**************************************************************************/
/*  forge_tl_dock.cpp                                                     */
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

#include "forge_tl_dock.h"

#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "editor/editor_data.h"
#include "editor/editor_interface.h"
#include "editor/docks/editor_dock_manager.h"
#include "scene/animation/animation_player.h"
#include "scene/gui/box_container.h"
#include "scene/gui/label.h"
#include "scene/resources/animation.h"

ForgeTimelineDock::ForgeTimelineDock() {
	set_title("Línea de tiempo");
	set_default_slot(EditorDock::DOCK_SLOT_BOTTOM);
	set_available_layouts(EditorDock::DOCK_LAYOUT_HORIZONTAL | EditorDock::DOCK_LAYOUT_FLOATING);

	VBoxContainer *root = memnew(VBoxContainer);
	root->add_theme_constant_override("separation", 3);
	add_child(root);

	HBoxContainer *top = memnew(HBoxContainer);
	root->add_child(top);

	transport = memnew(ForgeTLTransport);
	top->add_child(transport);

	status_label = memnew(Label);
	status_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	status_label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
	top->add_child(status_label);

	HBoxContainer *body = memnew(HBoxContainer);
	body->add_theme_constant_override("separation", 2);
	body->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	root->add_child(body);

	VBoxContainer *left = memnew(VBoxContainer);
	left->add_theme_constant_override("separation", 0);
	body->add_child(left);

	Control *corner = memnew(Control);
	corner->set_custom_minimum_size(Size2(175, 34));
	left->add_child(corner);

	track_list = memnew(ForgeTLTrackList);
	track_list->set_custom_minimum_size(Size2(175, 150));
	track_list->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	track_list->connect("tracks_changed", callable_mp(this, &ForgeTimelineDock::_on_tracks_changed));
	left->add_child(track_list);

	VBoxContainer *right = memnew(VBoxContainer);
	right->add_theme_constant_override("separation", 0);
	right->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	right->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	body->add_child(right);

	ruler = memnew(ForgeTLRuler);
	ruler->connect("time_changed", callable_mp(this, &ForgeTimelineDock::_on_ruler_time_changed));
	ruler->connect("view_changed", callable_mp(this, &ForgeTimelineDock::_on_view_changed));
	right->add_child(ruler);

	keyframe_area = memnew(ForgeTLKeyframes);
	keyframe_area->set_custom_minimum_size(Size2(0, 150));
	keyframe_area->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	keyframe_area->connect("view_changed", callable_mp(this, &ForgeTimelineDock::_on_view_changed));
	right->add_child(keyframe_area);

	transport->connect("play_toggled", callable_mp(this, &ForgeTimelineDock::_on_transport_play_toggled));
	transport->connect("step", callable_mp(this, &ForgeTimelineDock::_on_transport_step));
	transport->connect("jump", callable_mp(this, &ForgeTimelineDock::_on_transport_jump));
	transport->connect("loop_toggled", callable_mp(this, &ForgeTimelineDock::_on_transport_loop_toggled));

	EditorInterface::get_singleton()->get_selection()->connect("selection_changed", callable_mp(this, &ForgeTimelineDock::_on_selection_changed));
}

void ForgeTimelineDock::_ensure_player() {
	if (player && player->is_inside_tree()) {
		return;
	}
	Node *scene_root = EditorInterface::get_singleton()->get_edited_scene_root();
	if (!scene_root) {
		return;
	}

	AnimationPlayer *found = nullptr;
	List<Node *> stack;
	stack.push_back(scene_root);
	while (!stack.is_empty()) {
		Node *n = stack.front()->get();
		stack.pop_front();
		AnimationPlayer *ap = Object::cast_to<AnimationPlayer>(n);
		if (ap) {
			found = ap;
			break;
		}
		for (int i = 0; i < n->get_child_count(); i++) {
			stack.push_back(n->get_child(i));
		}
	}

	if (!found) {
		AnimationPlayer *ap = memnew(AnimationPlayer);
		ap->set_name("AnimationPlayer");
		scene_root->add_child(ap);
		ap->set_owner(scene_root);
		found = ap;
	}

	player = found;
	_update_current_animation();
}

void ForgeTimelineDock::_update_current_animation() {
	if (!player) {
		current_anim = Ref<Animation>();
	} else {
		LocalVector<StringName> anims;
		player->get_animation_list(&anims);
		if (anims.is_empty()) {
			Ref<Animation> anim;
			anim.instantiate();
			anim->set_length(1.0);
			Ref<AnimationLibrary> lib;
			lib.instantiate();
			lib->add_animation("animacion", anim);
			player->add_animation_library("", lib);
			current_anim_name = "animacion";
			current_anim = anim;
		} else {
			current_anim_name = anims[0];
			current_anim = player->get_animation(anims[0]);
		}
	}

	const double len = current_anim.is_valid() ? current_anim->get_length() : 1.0;
	ruler->set_animation(current_anim);
	ruler->set_length(len);
	keyframe_area->set_animation(current_anim);
	keyframe_area->set_length(len);
	track_list->set_animation(current_anim);
	_update_status();
}

void ForgeTimelineDock::_update_status() {
	if (!player) {
		status_label->set_text(TTR("Abre una escena."));
		return;
	}
	if (current_anim.is_valid()) {
		status_label->set_text(vformat(TTR("%d pistas"), current_anim->get_track_count()));
	} else {
		status_label->set_text(TTR("Sin animación."));
	}
}

void ForgeTimelineDock::_set_time(double p_time, bool p_snap) {
	const double fps = current_anim.is_valid() && current_anim->get_step() > 0.0 ? current_anim->get_step() : 30.0;
	const double max_len = current_anim.is_valid() ? current_anim->get_length() : 1.0;
	time = CLAMP(p_time, 0.0, MAX(max_len, 0.001));
	if (p_snap && fps > 0.0) {
		time = Math::round(time * fps) / fps;
	}
	ruler->set_time(time);
	if (player && current_anim.is_valid()) {
		player->seek(time, true);
	}
	transport->set_frame_text(String::num(int(Math::round(time * fps)), 0));
}

void ForgeTimelineDock::_on_ruler_time_changed(double p_time) {
	_set_time(p_time, true);
}

void ForgeTimelineDock::_on_view_changed(float p_pps, float p_scroll) {
	if (ruler->get_pixels_per_second() != p_pps) {
		ruler->set_pixels_per_second(p_pps);
	}
	ruler->set_scroll_offset(p_scroll);
	if (keyframe_area->get_pixels_per_second() != p_pps) {
		keyframe_area->set_pixels_per_second(p_pps);
	}
	keyframe_area->set_scroll_offset(p_scroll);
}

void ForgeTimelineDock::_on_tracks_changed() {
	keyframe_area->set_tracks(track_list->visible_tracks());
}

void ForgeTimelineDock::_on_selection_changed() {
	if (!player || !player->is_inside_tree()) {
		_ensure_player();
	}
	_update_current_animation();
}

void ForgeTimelineDock::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE:
			_ensure_player();
			break;
		case NOTIFICATION_PROCESS:
			if (playing && player && current_anim.is_valid()) {
				_set_time(player->get_current_animation_position(), false);
				const double fps = current_anim->get_step() > 0.0 ? 1.0 / current_anim->get_step() : 30.0;
				transport->set_fps_text(String::num(Math::round(fps), 0) + " fps");
			}
			break;
		default:
			break;
	}
}

void ForgeTimelineDock::_bind_methods() {
	ClassDB::bind_method(D_METHOD("_on_transport_play_toggled", "playing"), &ForgeTimelineDock::_on_transport_play_toggled);
	ClassDB::bind_method(D_METHOD("_on_transport_step", "direction"), &ForgeTimelineDock::_on_transport_step);
	ClassDB::bind_method(D_METHOD("_on_transport_jump", "direction"), &ForgeTimelineDock::_on_transport_jump);
	ClassDB::bind_method(D_METHOD("_on_transport_loop_toggled", "loop"), &ForgeTimelineDock::_on_transport_loop_toggled);
}

void ForgeTimelineDock::_on_transport_play_toggled(bool p_playing) {
	playing = p_playing;
	transport->set_playing(p_playing);
	if (player && current_anim.is_valid()) {
		if (playing) {
			player->play(current_anim_name);
		} else {
			player->pause();
		}
	}
	set_process(playing);
}

void ForgeTimelineDock::_on_transport_step(int p_direction) {
	const double fps = current_anim.is_valid() && current_anim->get_step() > 0.0 ? current_anim->get_step() : 1.0 / 30.0;
	_set_time(time + p_direction / fps, true);
}

void ForgeTimelineDock::_on_transport_jump(int p_direction) {
	_set_time(p_direction < 0 ? 0.0 : ruler->get_length(), true);
}

void ForgeTimelineDock::_on_transport_loop_toggled(bool p_loop) {
	if (current_anim.is_valid()) {
		current_anim->set_loop_mode(p_loop ? Animation::LOOP_LINEAR : Animation::LOOP_NONE);
	}
	transport->set_loop(p_loop);
}

void ForgeTimelineDock::edit(AnimationPlayer *p_player) {
	if (player != p_player) {
		player = p_player;
		_update_current_animation();
	}
}

ForgeTimelineDockPlugin::ForgeTimelineDockPlugin() {
	dock = memnew(ForgeTimelineDock);
	EditorDockManager::get_singleton()->add_dock(dock);
}

void ForgeTimelineDockPlugin::edit(Object *p_object) {
	AnimationPlayer *ap = Object::cast_to<AnimationPlayer>(p_object);
	if (ap && dock) {
		dock->edit(ap);
	}
}

bool ForgeTimelineDockPlugin::handles(Object *p_object) const {
	return Object::cast_to<AnimationPlayer>(p_object) != nullptr;
}

void ForgeTimelineDockPlugin::make_visible(bool p_visible) {
	if (p_visible && dock) {
		EditorDockManager::get_singleton()->focus_dock(dock);
	}
}
