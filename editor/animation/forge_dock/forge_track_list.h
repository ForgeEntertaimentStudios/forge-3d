#pragma once

#include "scene/gui/control.h"

class Animation;

/**
 * ForgeTrackList — Fase 1
 *
 * Columna izquierda fija con los nombres de pista agrupados por nodo
 * (posición/rotación/escala como subcanales). Solo lectura en Fase 1.
 * Señal "row_toggled" (int fila) para expandir/colapsar.
 */
class ForgeTrackList : public Control {
	GDCLASS(ForgeTrackList, Control);

public:
	struct Channel {
		String label;
		int track = -1;
	};

	struct Row {
		String name;
		NodePath path;
		Vector<Channel> channels;
		bool expanded = false;
	};

private:
	Vector<Row> rows;
	Ref<Animation> animation;
	float row_height = 28.0f;
	int selected_row = -1;

	int _row_at(float p_y) const;

protected:
	void _notification(int p_what);
	virtual void gui_input(const Ref<InputEvent> &p_event) override;
	static void _bind_methods();

public:
	void set_animation(const Ref<Animation> &p_animation);
	const Ref<Animation> &get_animation() const { return animation; }
	void set_row_height(float p_height);
	void refresh();

	ForgeTrackList();
};
