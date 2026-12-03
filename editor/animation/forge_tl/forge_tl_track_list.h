#pragma once

#include "scene/gui/control.h"

class Animation;

/**
 * ForgeTLTrackList — estilo Blender, táctil.
 *
 * Columna izquierda fija: una fila por objeto y subcanales
 * (Posición / Rotación / Escala) desplegables. Toca la flecha para expandir.
 * Señal "tracks_changed"() cuando cambia el desplegado.
 */
class ForgeTLTrackList : public Control {
	GDCLASS(ForgeTLTrackList, Control);

public:
	struct Channel {
		String label;
		int track = -1;
	};

	struct Row {
		String name;
		NodePath path;
		Vector<Channel> channels;
		bool expanded = true;
	};

private:
	Vector<Row> rows;
	Ref<Animation> animation;
	float row_height = 26.0f;

	int _hit(float p_y, int &r_channel) const;
	void _rebuild();

protected:
	void _notification(int p_what);
	virtual void gui_input(const Ref<InputEvent> &p_event) override;
	static void _bind_methods();

public:
	void set_animation(const Ref<Animation> &p_animation);
	const Ref<Animation> &get_animation() const { return animation; }
	void set_row_height(float p_height);
	void refresh();
	const Vector<int> &visible_tracks() const { return flat_tracks; }

	ForgeTLTrackList();

private:
	Vector<int> flat_tracks;
};
