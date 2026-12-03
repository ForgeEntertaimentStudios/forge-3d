#pragma once

#include "scene/gui/control.h"

class Animation;

/**
 * ForgeTLKeyframes — estilo Blender, táctil.
 *
 * Área de keyframes alineada verticalmente con la lista de pistas.
 * Un dedo: desplazar. Dos dedos: zoom (pellizco) + desplazar.
 * Señal "view_changed"(float pps, float scroll).
 */
class ForgeTLKeyframes : public Control {
	GDCLASS(ForgeTLKeyframes, Control);

private:
	Ref<Animation> animation;
	Vector<int> tracks;
	double length = 1.0;
	float pixels_per_second = 90.0f;
	float scroll_offset = 0.0f;
	float row_height = 26.0f;

	bool one_scroll = false;
	bool two_finger = false;
	float drag_x0 = 0.0f;
	float scroll0 = 0.0f;
	float pinch_dist = 1.0f;
	float pinch_pps = 90.0f;
	Vector2 ta;
	Vector2 tb;

	float _time_to_x(double p_time) const;

protected:
	void _notification(int p_what);
	virtual void gui_input(const Ref<InputEvent> &p_event) override;
	static void _bind_methods();

public:
	void set_animation(const Ref<Animation> &p_animation);
	void set_tracks(const Vector<int> &p_tracks);
	void set_length(double p_length);
	void set_pixels_per_second(float p_pps);
	float get_pixels_per_second() const { return pixels_per_second; }
	void set_scroll_offset(float p_offset);
	float get_scroll_offset() const { return scroll_offset; }
	void set_row_height(float p_height);
	void refresh();

	ForgeTLKeyframes();
};
