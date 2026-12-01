#pragma once

#include "scene/gui/control.h"

class Animation;

/**
 * ForgeKeyframeArea — Fase 1
 *
 * Área de keyframes alineada con la lista de pistas. Keyframes en diamante.
 * Un dedo: desplazar. Dos dedos (pellizco): zoom + desplazamiento conjunto.
 * Solo lectura en Fase 1. Señal "view_changed" para sincronizar con la regla.
 */
class ForgeKeyframeArea : public Control {
	GDCLASS(ForgeKeyframeArea, Control);

private:
	Ref<Animation> animation;
	Vector<int> visible_rows; // track índices visibles en orden.

	double length = 1.0;
	float pixels_per_second = 90.0f;
	float scroll_offset = 0.0f;
	float row_height = 28.0f;

	bool one_finger_scroll = false;
	bool two_finger_gesture = false;
	float drag_origin_x = 0.0f;
	float scroll_origin = 0.0f;
	float pinch_origin_dist = 0.0f;
	float pinch_origin_pps = 0.0f;
	float pinch_origin_scroll = 0.0f;
	Vector2 touch_a;
	Vector2 touch_b;

	float _time_to_x(double p_time) const;

protected:
	void _notification(int p_what);
	virtual void gui_input(const Ref<InputEvent> &p_event) override;
	static void _bind_methods();

public:
	void set_animation(const Ref<Animation> &p_animation);
	void set_visible_tracks(const Vector<int> &p_tracks);
	void set_length(double p_length);
	void set_pixels_per_second(float p_pps);
	float get_pixels_per_second() const { return pixels_per_second; }
	void set_scroll_offset(float p_offset);
	float get_scroll_offset() const { return scroll_offset; }
	void set_row_height(float p_height);
	void refresh();

	ForgeKeyframeArea();
};
