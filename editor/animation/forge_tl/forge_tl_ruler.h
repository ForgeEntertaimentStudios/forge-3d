#pragma once

#include "scene/gui/control.h"

class Animation;

/**
 * ForgeTLRuler — estilo Blender, táctil.
 *
 * Regla temporal con cabezal (playhead) arrastrable y snap a fotogramas.
 * Un dedo arrastra el cabezal; dos dedos hacen zoom y desplazamiento.
 * Señal "time_changed"(double).
 */
class ForgeTLRuler : public Control {
	GDCLASS(ForgeTLRuler, Control);

private:
	Ref<Animation> animation;
	double time = 0.0;
	double length = 1.0;
	double fps = 30.0;
	float pixels_per_second = 90.0f;
	float scroll_offset = 0.0f;

	bool dragging = false;
	bool two_finger = false;
	float pinch_dist = 0.0f;
	float pinch_pps = 0.0f;
	float pinch_scroll = 0.0f;
	float pinch_anchor_time = 0.0f;
	Vector2 touch_a;
	Vector2 touch_b;

	float _time_to_x(double p_time) const;
	double _x_to_time(float p_x) const;
	double _snap(double p_time) const;

protected:
	void _notification(int p_what);
	virtual void gui_input(const Ref<InputEvent> &p_event) override;
	static void _bind_methods();

public:
	void set_animation(const Ref<Animation> &p_animation);
	void set_time(double p_time);
	double get_time() const { return time; }
	void set_length(double p_length);
	double get_length() const { return length; }
	void set_fps(double p_fps);
	void set_pixels_per_second(float p_pps);
	float get_pixels_per_second() const { return pixels_per_second; }
	void set_scroll_offset(float p_offset);
	float get_scroll_offset() const { return scroll_offset; }

	ForgeTLRuler();
};
