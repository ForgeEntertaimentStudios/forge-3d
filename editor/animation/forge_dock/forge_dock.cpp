/**************************************************************************/
/*  forge_dock.cpp                                                        */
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

#include "forge_dock.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/resource_loader.h"
#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "editor/editor_data.h"
#include "editor/editor_interface.h"
#include "editor/editor_node.h"
#include "editor/editor_undo_redo_manager.h"
#include "editor/docks/editor_dock_manager.h"
#include "editor/file_system/editor_file_system.h"
#include "editor/gui/editor_file_dialog.h"
#include "editor/settings/editor_settings.h"
#include "scene/animation/animation_player.h"
#include "scene/gui/box_container.h"
#include "scene/gui/label.h"
#include "scene/resources/packed_scene.h"

// ---------------------------------------------------------------------------
// Construcción del dock: diseño limpio en dos filas.
//   Fila 1: transporte (izquierda) + estado (derecha).
//   Fila 2: [lista de pistas | regla+keyframes] en un solo HBox.
// ---------------------------------------------------------------------------
ForgeAnimationDock::ForgeAnimationDock() {
	set_title("Línea de tiempo");
	set_default_slot(EditorDock::DOCK_SLOT_BOTTOM);
	set_available_layouts(EditorDock::DOCK_LAYOUT_HORIZONTAL | EditorDock::DOCK_LAYOUT_FLOATING);

	VBoxContainer *root = memnew(VBoxContainer);
	root->add_theme_constant_override("separation", 4);
	add_child(root);

	// Fila 1: transporte + estado.
	HBoxContainer *top = memnew(HBoxContainer);
	root->add_child(top);

	transport = memnew(ForgeTransportBar);
	top->add_child(transport);

	status_label = memnew(Label);
	status_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	status_label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
	top->add_child(status_label);

	// Fila 2: cuerpo.
	body = memnew(HBoxContainer);
	body->add_theme_constant_override("separation", 2);
	body->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	root->add_child(body);

	// Columna izquierda fija: esquina + lista de pistas.
	left_column = memnew(VBoxContainer);
	left_column->add_theme_constant_override("separation", 0);
	body->add_child(left_column);

	Control *corner = memnew(Control);
	corner->set_custom_minimum_size(Size2(170, 34));
	left_column->add_child(corner);

	track_list = memnew(ForgeTrackList);
	track_list->set_custom_minimum_size(Size2(170, 160));
	track_list->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	track_list->connect("row_toggled", callable_mp(this, &ForgeAnimationDock::_on_row_toggled));
	left_column->add_child(track_list);

	// Columna derecha: regla + área de keyframes alineadas.
	right_column = memnew(VBoxContainer);
	right_column->add_theme_constant_override("separation", 0);
	right_column->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	right_column->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	body->add_child(right_column);

	ruler = memnew(ForgeHeadRuler);
	ruler->connect("time_changed", callable_mp(this, &ForgeAnimationDock::_on_ruler_time_changed));
	right_column->add_child(ruler);

	keyframe_area = memnew(ForgeKeyframeArea);
	keyframe_area->set_custom_minimum_size(Size2(0, 160));
	keyframe_area->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	keyframe_area->connect("view_changed", callable_mp(this, &ForgeAnimationDock::_on_view_changed));
	right_column->add_child(keyframe_area);

	// Conexiones del transporte.
	transport->connect("play_toggled", callable_mp(this, &ForgeAnimationDock::_on_transport_play_toggled));
	transport->connect("step", callable_mp(this, &ForgeAnimationDock::_on_transport_step));
	transport->connect("loop_toggled", callable_mp(this, &ForgeAnimationDock::_on_transport_loop_toggled));

	// Auto-vinculación al abrir la escena.
	EditorInterface::get_singleton()->get_selection()->connect("selection_changed", callable_mp(this, &ForgeAnimationDock::_on_selection_changed));
}

// ---------------------------------------------------------------------------
// Auto-vinculación: busca o crea el AnimationPlayer de la escena.
// ---------------------------------------------------------------------------
void ForgeAnimationDock::_ensure_player() {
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

void ForgeAnimationDock::_auto_link_player() {
	_ensure_player();
}

void ForgeAnimationDock::_update_current_animation() {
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
			lib->add_animation("nueva_animacion", anim);
			player->add_animation_library("", lib);
			current_anim_name = "nueva_animacion";
			current_anim = anim;
		} else {
			current_anim_name = anims[0];
			current_anim = player->get_animation(anims[0]);
		}
	}

	const double len = current_anim.is_valid() ? current_anim->get_length() : 1.0;
	track_list->set_animation(current_anim);
	keyframe_area->set_animation(current_anim);
	ruler->set_length(len);
	keyframe_area->set_length(len);

	Vector<int> tracks;
	if (current_anim.is_valid()) {
		for (int i = 0; i < current_anim->get_track_count(); i++) {
			tracks.push_back(i);
		}
	}
	keyframe_area->set_visible_tracks(tracks);
	_update_status();
}

void ForgeAnimationDock::_update_status() {
	if (!player) {
		status_label->set_text(TTR("Abre una escena para usar la línea de tiempo."));
		return;
	}
	if (current_anim.is_valid()) {
		status_label->set_text(vformat(TTR("%d pistas"), current_anim->get_track_count()));
	} else {
		status_label->set_text(TTR("Sin animación."));
	}
}

void ForgeAnimationDock::_set_time(double p_time, bool p_snap) {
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
	transport->set_time_text(String::num(time, 2) + " s");
}

void ForgeAnimationDock::_on_ruler_time_changed(double p_time) {
	_set_time(p_time, true);
}

void ForgeAnimationDock::_on_view_changed(float p_pps, float p_scroll) {
	ruler->set_pixels_per_second(p_pps);
	ruler->set_scroll_offset(p_scroll);
}

void ForgeAnimationDock::_on_row_toggled(int p_row) {
	Vector<int> tracks;
	if (current_anim.is_valid()) {
		for (int i = 0; i < current_anim->get_track_count(); i++) {
			tracks.push_back(i);
		}
	}
	keyframe_area->set_visible_tracks(tracks);
}

void ForgeAnimationDock::_on_selection_changed() {
	if (!player || !player->is_inside_tree()) {
		_ensure_player();
	}
	_update_current_animation();
}

void ForgeAnimationDock::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			_auto_link_player();
		} break;
		case NOTIFICATION_PROCESS: {
			if (playing && player && current_anim.is_valid()) {
				_set_time(player->get_current_animation_position(), false);
				double fps = current_anim->get_step() > 0.0 ? 1.0 / current_anim->get_step() : 30.0;
				transport->set_fps_text(String::num(Math::round(fps), 0) + " fps");
			}
		} break;
		default:
			break;
	}
}

void ForgeAnimationDock::_bind_methods() {
	ClassDB::bind_method(D_METHOD("_on_transport_play_toggled", "playing"), &ForgeAnimationDock::_on_transport_play_toggled);
	ClassDB::bind_method(D_METHOD("_on_transport_step", "direction"), &ForgeAnimationDock::_on_transport_step);
	ClassDB::bind_method(D_METHOD("_on_transport_loop_toggled", "loop"), &ForgeAnimationDock::_on_transport_loop_toggled);
}

void ForgeAnimationDock::_on_transport_play_toggled(bool p_playing) {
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

void ForgeAnimationDock::_on_transport_step(int p_direction) {
	const double fps = current_anim.is_valid() && current_anim->get_step() > 0.0 ? current_anim->get_step() : 1.0 / 30.0;
	_set_time(time + p_direction / fps, true);
}

void ForgeAnimationDock::_on_transport_loop_toggled(bool p_loop) {
	loop = p_loop;
	if (current_anim.is_valid()) {
		current_anim->set_loop_mode(p_loop ? Animation::LOOP_LINEAR : Animation::LOOP_NONE);
	}
	transport->set_loop(p_loop);
}

void ForgeAnimationDock::edit(AnimationPlayer *p_player) {
	if (player != p_player) {
		player = p_player;
		_update_current_animation();
	}
}

// ---------------------------------------------------------------------------
// Plugin + menú principal > Herramientas > Importar modelo 3D.
// ---------------------------------------------------------------------------
ForgeAnimationDockPlugin::ForgeAnimationDockPlugin() {
	dock = memnew(ForgeAnimationDock);
	EditorDockManager::get_singleton()->add_dock(dock);

	EditorNode::get_singleton()->add_tool_menu_item(TTR("Importar modelo 3D"), callable_mp_static(&ForgeAnimationDockPlugin::import_model_dialog));
}

void ForgeAnimationDockPlugin::import_model_dialog() {
	EditorFileDialog *dialog = memnew(EditorFileDialog);
	dialog->set_file_mode(FileDialog::FILE_MODE_OPEN_FILE);
	dialog->set_access(FileDialog::ACCESS_FILESYSTEM);
	dialog->set_title(TTR("Importar modelo 3D"));
	dialog->add_filter("*.glb, *.gltf ; glTF 2.0");
	dialog->add_filter("*.obj ; Wavefront OBJ");
	dialog->add_filter("*.fbx ; FBX");
	dialog->add_filter("*.dae ; Collada");
	dialog->connect("file_selected", callable_mp_static(&ForgeAnimationDockPlugin::_import_model_selected));
	EditorInterface::get_singleton()->get_base_control()->add_child(dialog);
	dialog->popup_centered_ratio(0.8f);
}

void ForgeAnimationDockPlugin::_import_model_selected(const String &p_path) {
	Node *scene_root = EditorInterface::get_singleton()->get_edited_scene_root();
	ERR_FAIL_NULL_MSG(scene_root, "Abre una escena antes de importar un modelo.");

	const String res_dir = "res://models";
	const String abs_dir = ProjectSettings::get_singleton()->globalize_path(res_dir);
	Error err = DirAccess::make_dir_recursive_absolute(abs_dir);
	ERR_FAIL_COND_MSG(err != OK && err != ERR_ALREADY_EXISTS, "No se pudo crear la carpeta models/.");

	const String res_path = res_dir.path_join(p_path.get_file());
	err = DirAccess::copy_absolute(p_path, ProjectSettings::get_singleton()->globalize_path(res_path));
	ERR_FAIL_COND_MSG(err != OK, "No se pudo copiar el modelo al proyecto.");

	EditorFileSystem::get_singleton()->scan();

	Ref<PackedScene> packed = ResourceLoader::load(res_path, "PackedScene", ResourceLoader::CACHE_MODE_REUSE);
	if (packed.is_null()) {
		return;
	}

	Node *instance = packed->instantiate();
	ERR_FAIL_NULL_MSG(instance, "No se pudo instanciar el modelo importado.");
	instance->set_name(p_path.get_file().get_basename());

	EditorUndoRedoManager *undo_redo = EditorInterface::get_singleton()->get_editor_undo_redo();
	undo_redo->create_action(TTR("Importar modelo 3D"));
	undo_redo->add_do_method(scene_root, "add_child", instance);
	undo_redo->add_undo_method(scene_root, "remove_child", instance);
	undo_redo->add_do_method(instance, "set_owner", scene_root);
	undo_redo->commit_action();

	EditorInterface::get_singleton()->get_selection()->clear();
	EditorInterface::get_singleton()->get_selection()->add_node(instance);
}

void ForgeAnimationDockPlugin::edit(Object *p_object) {
	AnimationPlayer *ap = Object::cast_to<AnimationPlayer>(p_object);
	if (ap && dock) {
		dock->edit(ap);
	}
}

bool ForgeAnimationDockPlugin::handles(Object *p_object) const {
	return Object::cast_to<AnimationPlayer>(p_object) != nullptr;
}

void ForgeAnimationDockPlugin::make_visible(bool p_visible) {
	if (p_visible && dock) {
		EditorDockManager::get_singleton()->focus_dock(dock);
	}
}
