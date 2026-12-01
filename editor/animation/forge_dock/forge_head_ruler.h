#pragma once

#include "scene/gui/control.h"

/**
 * ForgeHeadRuler — Fase 1
 *
 * Regla temporal con cabezal arrastrable. El cabezal hace snap al frame
 * más cercano según los fps actuales. Señal "time_changed" (double).
 */
class ForgeHeadRuler : public Control {
	GDCLASS(ForgeHeadRuler, Control);

private:
	double time = 0.0;
	double length = 1.0;
	double fps = 30.0;
	float pixels_per_second = 90.0f;
	float scroll_offset = 0.0f;

	bool dragging = false;

	float _time_to_x(double p_time) const;
	double _x_to_time(float p_x) const;
	double _snap(double p_time) const;

protected:
	void _notification(int p_what);
	virtual void gui_input(const Ref<InputEvent> &p_event) override;
	static void _bind_methods();

public:
	void set_time(double p_time);
	double get_time() const { return time; }
	void set_length(double p_length);
	void set_fps(double p_fps);
	void set_pixels_per_second(float p_pps);
	float get_pixels_per_second() const { return pixels_per_second; }
	void set_scroll_offset(float p_offset);
	float get_scroll_offset() const { return scroll_offset; }

	ForgeHeadRuler();
};
