#pragma once

#include "editor/animation/forge_tl/forge_tl_keyframe_area.h"
#include "editor/animation/forge_tl/forge_tl_ruler.h"
#include "editor/animation/forge_tl/forge_tl_track_list.h"
#include "editor/animation/forge_tl/forge_tl_transport.h"
#include "editor/docks/editor_dock.h"
#include "editor/plugins/editor_plugin.h"

class AnimationPlayer;
class Label;

/**
 * ForgeTimelineDock — timeline táctil estilo Blender (Fase 1).
 *
 * Piezas (un archivo por pieza):
 *  - forge_tl_transport   : reproducción, frame ±, saltos, repetir, tiempo/fps.
 *  - forge_tl_ruler       : regla con cabezal arrastrable, snap y zoom 2 dedos.
 *  - forge_tl_track_list  : columna izquierda fija con pistas desplegables.
 *  - forge_tl_keyframe_area: keyframes con zoom/desplazamiento táctil.
 *
 * Se auto-vincula al AnimationPlayer de la escena (lo crea si no existe).
 */
class ForgeTimelineDock : public EditorDock {
	GDCLASS(ForgeTimelineDock, EditorDock);

private:
	AnimationPlayer *player = nullptr;
	Ref<Animation> current_anim;
	StringName current_anim_name;

	ForgeTLTransport *transport = nullptr;
	ForgeTLRuler *ruler = nullptr;
	ForgeTLTrackList *track_list = nullptr;
	ForgeTLKeyframes *keyframe_area = nullptr;
	Label *status_label = nullptr;

	double time = 0.0;
	bool playing = false;

	void _ensure_player();
	void _update_current_animation();
	void _update_status();
	void _set_time(double p_time, bool p_snap = true);
	void _on_transport_play_toggled(bool p_playing);
	void _on_transport_step(int p_direction);
	void _on_transport_jump(int p_direction);
	void _on_transport_loop_toggled(bool p_loop);
	void _on_ruler_time_changed(double p_time);
	void _on_view_changed(float p_pps, float p_scroll);
	void _on_tracks_changed();
	void _on_selection_changed();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void edit(AnimationPlayer *p_player);

	ForgeTimelineDock();
};

class ForgeTimelineDockPlugin : public EditorPlugin {
	GDCLASS(ForgeTimelineDockPlugin, EditorPlugin);

private:
	ForgeTimelineDock *dock = nullptr;

public:
	virtual void edit(Object *p_object) override;
	virtual bool handles(Object *p_object) const override;
	virtual void make_visible(bool p_visible) override;

	ForgeTimelineDockPlugin();
};
