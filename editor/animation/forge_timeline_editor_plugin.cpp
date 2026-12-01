/**************************************************************************/
/*  forge_timeline_editor_plugin.cpp                                      */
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

#include "forge_timeline_editor_plugin.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/resource_loader.h"
#include "core/object/callable_mp.h"
#include "editor/editor_data.h"
#include "editor/editor_interface.h"
#include "editor/editor_undo_redo_manager.h"
#include "editor/file_system/editor_file_system.h"
#include "editor/gui/editor_file_dialog.h"
#include "scene/3d/node_3d.h"
#include "scene/animation/animation_player.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/label.h"
#include "scene/main/node.h"
#include "scene/resources/packed_scene.h"

ForgeTimelineEditorPlugin::ForgeTimelineEditorPlugin() {
	panel = memnew(VBoxContainer);

	HBoxContainer *toolbar = memnew(HBoxContainer);

	insert_key_button = memnew(Button);
	insert_key_button->set_text(TTR("Insert Keyframe"));
	insert_key_button->set_tooltip_text(TTR("Insert a keyframe on the selected track at the current playhead position."));
	insert_key_button->connect("pressed", callable_mp(this, &ForgeTimelineEditorPlugin::_on_insert_key_pressed));
	toolbar->add_child(insert_key_button);

	import_model_button = memnew(Button);
	import_model_button->set_text(TTR("Import 3D Model"));
	import_model_button->set_tooltip_text(TTR("Import a 3D model (glTF, OBJ, FBX, Collada) into the current scene."));
	import_model_button->connect("pressed", callable_mp(this, &ForgeTimelineEditorPlugin::_on_import_model_pressed));
	toolbar->add_child(import_model_button);

	status_label = memnew(Label);
	status_label->set_text(TTR("Select an AnimationPlayer to use the timeline."));
	status_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	toolbar->add_child(status_label);

	panel->add_child(toolbar);

	timeline = memnew(ForgeTimeline);
	timeline->set_custom_minimum_size(Size2(0, 220));
	timeline->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	timeline->connect("insert_key_requested", callable_mp(this, &ForgeTimelineEditorPlugin::_insert_keyframe));
	panel->add_child(timeline);

	import_dialog = memnew(EditorFileDialog);
	import_dialog->set_file_mode(FileDialog::FILE_MODE_OPEN_FILE);
	import_dialog->set_access(FileDialog::ACCESS_FILESYSTEM);
	import_dialog->set_title(TTR("Import 3D Model"));
	import_dialog->add_filter("*.glb, *.gltf ; glTF 2.0");
	import_dialog->add_filter("*.obj ; Wavefront OBJ");
	import_dialog->add_filter("*.fbx ; FBX");
	import_dialog->add_filter("*.dae ; Collada");
	import_dialog->connect("file_selected", callable_mp(this, &ForgeTimelineEditorPlugin::_on_import_file_selected));
	panel->add_child(import_dialog);

	EditorInterface::get_singleton()->get_selection()->connect("selection_changed", callable_mp(this, &ForgeTimelineEditorPlugin::_on_selection_changed));

	add_control_to_bottom_panel(panel, "Forge Timeline");
}

bool ForgeTimelineEditorPlugin::handles(Object *p_object) const {
	return Object::cast_to<AnimationPlayer>(p_object) != nullptr;
}

void ForgeTimelineEditorPlugin::edit(Object *p_object) {
	player = Object::cast_to<AnimationPlayer>(p_object);
	_update_buttons();
}

void ForgeTimelineEditorPlugin::make_visible(bool p_visible) {
	if (p_visible) {
		_update_buttons();
	}
}

void ForgeTimelineEditorPlugin::_update_buttons() {
	const bool has_player = player != nullptr && player->is_inside_tree();
	insert_key_button->set_disabled(!has_player);

	if (!has_player) {
		status_label->set_text(TTR("Select an AnimationPlayer to use the timeline."));
		current_animation = Ref<Animation>();
		timeline->set_animation(Ref<Animation>(), nullptr);
		return;
	}

	LocalVector<StringName> anims;
	player->get_animation_list(&anims);
	if (anims.is_empty()) {
		status_label->set_text(TTR("The selected AnimationPlayer has no animations."));
		current_animation = Ref<Animation>();
		timeline->set_animation(Ref<Animation>(), player);
		return;
	}

	StringName current = player->get_current_animation();
	if (current == StringName() || !anims.has(current)) {
		current = anims[0];
	}

	Ref<Animation> anim = player->get_animation(current);
	status_label->set_text(String(TTR("Animation:")) + " " + String(current));

	if (anim.is_valid() && anim != current_animation) {
		current_animation = anim;
		timeline->set_animation(anim, player->get_node_or_null(player->get_root_node()));
	}
}

void ForgeTimelineEditorPlugin::_on_selection_changed() {
	_update_buttons();
}

void ForgeTimelineEditorPlugin::_on_insert_key_pressed() {
	if (timeline) {
		timeline->_insert_keyframe();
	}
}

void ForgeTimelineEditorPlugin::_insert_keyframe(int p_track, double p_time) {
	if (current_animation.is_null() || player == nullptr) {
		return;
	}
	if (p_track < 0 || p_track >= current_animation->get_track_count()) {
		return;
	}

	// Sample the current value of the animated property so the new keyframe
	// starts from the state that is currently visible in the scene.
	Variant value;
	NodePath path = current_animation->track_get_path(p_track);
	Node *root = player->get_node_or_null(player->get_root_node());
	Node *target = nullptr;
	if (root) {
		target = root->get_node_or_null(NodePath(path.get_concatenated_names()));
	}

	Animation::TrackType type = current_animation->track_get_type(p_track);
	switch (type) {
		case Animation::TYPE_POSITION_3D: {
			Node3D *node3d = Object::cast_to<Node3D>(target);
			value = node3d ? Variant(node3d->get_position()) : Variant(Vector3());
		} break;
		case Animation::TYPE_ROTATION_3D: {
			Node3D *node3d = Object::cast_to<Node3D>(target);
			value = node3d ? Variant(node3d->get_quaternion()) : Variant(Quaternion());
		} break;
		case Animation::TYPE_SCALE_3D: {
			Node3D *node3d = Object::cast_to<Node3D>(target);
			value = node3d ? Variant(node3d->get_scale()) : Variant(Vector3(1, 1, 1));
		} break;
		default: {
			// Generic value track: read the property from the target node.
			if (target && path.get_subname_count() > 0) {
				value = target->get_indexed(path.get_subnames());
			}
			if (value.get_type() == Variant::NIL) {
				// Fall back to the value of the closest existing key.
				int key_count = current_animation->track_get_key_count(p_track);
				if (key_count > 0) {
					int closest = 0;
					double best = Math::abs(current_animation->track_get_key_time(p_track, 0) - p_time);
					for (int i = 1; i < key_count; i++) {
						double d = Math::abs(current_animation->track_get_key_time(p_track, i) - p_time);
						if (d < best) {
							best = d;
							closest = i;
						}
					}
					value = current_animation->track_get_key_value(p_track, closest);
				}
			}
		} break;
	}

	if (value.get_type() == Variant::NIL) {
		value = 0.0;
	}

	// Replace an existing key at the same time instead of duplicating it.
	int existing = -1;
	for (int i = 0; i < current_animation->track_get_key_count(p_track); i++) {
		if (Math::abs(current_animation->track_get_key_time(p_track, i) - p_time) < 0.0001) {
			existing = i;
			break;
		}
	}

	EditorUndoRedoManager *undo_redo = EditorInterface::get_singleton()->get_editor_undo_redo();
	ERR_FAIL_NULL(undo_redo);

	undo_redo->create_action(TTR("Insert Keyframe"));
	if (existing >= 0) {
		Variant old_value = current_animation->track_get_key_value(p_track, existing);
		undo_redo->add_do_method(current_animation.ptr(), "track_set_key_value", p_track, existing, value);
		undo_redo->add_undo_method(current_animation.ptr(), "track_set_key_value", p_track, existing, old_value);
	} else {
		undo_redo->add_do_method(current_animation.ptr(), "track_insert_key", p_track, p_time, value);
		undo_redo->add_undo_method(current_animation.ptr(), "track_remove_key_at_time", p_track, p_time);
	}
	undo_redo->commit_action();

	current_animation->set_length(MAX(current_animation->get_length(), p_time));
	timeline->refresh();
	timeline->set_time(p_time);
}

void ForgeTimelineEditorPlugin::_on_import_model_pressed() {
	import_dialog->popup_centered_ratio(0.8f);
}

void ForgeTimelineEditorPlugin::_on_import_file_selected(const String &p_path) {
	Node *scene_root = EditorInterface::get_singleton()->get_edited_scene_root();
	if (!scene_root) {
		status_label->set_text(TTR("Open a scene before importing a model."));
		return;
	}

	// Models picked from shared storage must be copied into the project so
	// the engine's import pipeline can process them.
	const String res_dir = "res://models";
	const String abs_dir = ProjectSettings::get_singleton()->globalize_path(res_dir);
	Error err = DirAccess::make_dir_recursive_absolute(abs_dir);
	if (err != OK && err != ERR_ALREADY_EXISTS) {
		status_label->set_text(TTR("Could not create the models folder."));
		return;
	}

	const String res_path = res_dir.path_join(p_path.get_file());
	const String abs_path = ProjectSettings::get_singleton()->globalize_path(res_path);
	err = DirAccess::copy_absolute(p_path, abs_path);
	if (err != OK) {
		status_label->set_text(String(TTR("Could not copy: ")) + p_path.get_file());
		return;
	}

	EditorFileSystem::get_singleton()->scan();

	Ref<PackedScene> scene = ResourceLoader::load(res_path, "PackedScene", ResourceLoader::CACHE_MODE_REUSE);
	if (scene.is_null()) {
		// The import may still be running; the file is already in the project
		// and can be instanced from the FileSystem dock once it finishes.
		status_label->set_text(TTR("Model copied to models/. Import in progress..."));
		return;
	}

	Node *instance = scene->instantiate();
	if (!instance) {
		status_label->set_text(String(TTR("Could not instantiate: ")) + p_path.get_file());
		return;
	}

	instance->set_name(p_path.get_file().get_basename());

	EditorUndoRedoManager *undo_redo = EditorInterface::get_singleton()->get_editor_undo_redo();
	ERR_FAIL_NULL(undo_redo);

	undo_redo->create_action(TTR("Import 3D Model"));
	undo_redo->add_do_method(scene_root, "add_child", instance);
	undo_redo->add_undo_method(scene_root, "remove_child", instance);
	undo_redo->add_do_method(instance, "set_owner", scene_root);
	undo_redo->commit_action();

	EditorInterface::get_singleton()->get_selection()->clear();
	EditorInterface::get_singleton()->get_selection()->add_node(instance);

	status_label->set_text(String(TTR("Imported: ")) + p_path.get_file());
}
