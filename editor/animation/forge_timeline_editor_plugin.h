/**************************************************************************/
/*  forge_timeline_editor_plugin.h                                        */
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

#include "editor/animation/forge_timeline.h"
#include "editor/plugins/editor_plugin.h"

class AnimationPlayer;
class Button;
class EditorFileDialog;
class EditorFileSystem;
class Label;
class VBoxContainer;

/**
 * ForgeTimelineEditorPlugin
 *
 * Hosts the touch friendly ForgeTimeline in the editor bottom panel and
 * provides the two actions that were missing from the v0.3.0 workflow:
 *
 *  - "Insert Keyframe": writes a keyframe on the selected track at the
 *    current playhead position, routed through the editor undo/redo stack.
 *  - "Import 3D Model": opens a file picker and imports the selected model
 *    (glTF, OBJ, FBX, Collada...) as a scene instance in the current scene.
 */
class ForgeTimelineEditorPlugin : public EditorPlugin {
	GDCLASS(ForgeTimelineEditorPlugin, EditorPlugin);

private:
	VBoxContainer *panel = nullptr;
	ForgeTimeline *timeline = nullptr;
	Button *insert_key_button = nullptr;
	Button *import_model_button = nullptr;
	Label *status_label = nullptr;
	EditorFileDialog *import_dialog = nullptr;

	AnimationPlayer *player = nullptr;
	Ref<Animation> current_animation;

	void _update_buttons();
	void _on_insert_key_pressed();
	void _on_import_model_pressed();
	void _on_import_file_selected(const String &p_path);
	void _on_selection_changed();
	void _insert_keyframe(int p_track, double p_time);

public:
	virtual String get_plugin_name() const override { return "Forge Timeline"; }
	virtual void edit(Object *p_object) override;
	virtual bool handles(Object *p_object) const override;
	virtual void make_visible(bool p_visible) override;

	ForgeTimelineEditorPlugin();
};
