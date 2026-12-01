/**************************************************************************/
/*  forge_dock.h                                                          */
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

#include "editor/animation/forge_dock/forge_head_ruler.h"
#include "editor/animation/forge_dock/forge_keyframe_area.h"
#include "editor/animation/forge_dock/forge_track_list.h"
#include "editor/animation/forge_dock/forge_transport_bar.h"
#include "editor/docks/editor_dock.h"
#include "editor/plugins/editor_plugin.h"

class AnimationPlayer;
class Button;
class ForgeHeadRuler;
class ForgePlayheadLayer;
class HBoxContainer;
class Label;
class VBoxContainer;

/**
 * ForgeAnimationDock — Fase 1
 *
 * Dock inferior de animación táctil. Piezas (un archivo por pieza):
 *  - forge_transport_bar: reproducir/pausa, frame ±, repetir, tiempo/fps.
 *  - forge_head_ruler: regla con cabezal arrastrable y snap a frames.
 *  - forge_track_list: columna izquierda fija con nombres de pista.
 *  - forge_keyframe_area: área de keyframes con zoom/desplazamiento a 2 dedos.
 *  - forge_playhead: capa del cabezal compartida entre regla y área.
 *
 * No pide seleccionar un AnimationPlayer: si la escena no tiene uno, lo crea
 * y lo vincula automáticamente.
 */
class ForgeAnimationDock : public EditorDock {
	GDCLASS(ForgeAnimationDock, EditorDock);

private:
	AnimationPlayer *player = nullptr;
	Ref<Animation> current_anim;
	StringName current_anim_name;

	ForgeTransportBar *transport = nullptr;
	ForgeHeadRuler *ruler = nullptr;
	ForgeTrackList *track_list = nullptr;
	ForgeKeyframeArea *keyframe_area = nullptr;

	HBoxContainer *body = nullptr;
	VBoxContainer *left_column = nullptr;
	VBoxContainer *right_column = nullptr;
	Label *status_label = nullptr;

	double time = 0.0;
	bool playing = false;
	bool loop = false;

	void _ensure_player();
	void _auto_link_player();
	void _update_current_animation();
	void _set_time(double p_time, bool p_snap = true);
	void _on_animation_changed();
	void _update_status();
	void _on_transport_play_toggled(bool p_playing);
	void _on_transport_step(int p_direction);
	void _on_transport_loop_toggled(bool p_loop);
	void _on_ruler_time_changed(double p_time);
	void _on_view_changed(float p_pps, float p_scroll);
	void _on_row_toggled(int p_row);
	void _on_selection_changed();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void edit(AnimationPlayer *p_player);
	AnimationPlayer *get_player() const { return player; }

	ForgeAnimationDock();
};

class ForgeAnimationDockPlugin : public EditorPlugin {
	GDCLASS(ForgeAnimationDockPlugin, EditorPlugin);

private:
	ForgeAnimationDock *dock = nullptr;

public:
	virtual void edit(Object *p_object) override;
	virtual bool handles(Object *p_object) const override;
	virtual void make_visible(bool p_visible) override;

	// Menú principal > Herramientas > "Importar modelo 3D".
	static void import_model_dialog();
	static void _import_model_selected(const String &p_path);

	ForgeAnimationDockPlugin();
};
