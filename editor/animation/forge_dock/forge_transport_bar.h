#pragma once

#include "scene/gui/box_container.h"

class Button;
class Label;

/**
 * ForgeTransportBar — Fase 1
 *
 * Barra superior del dock: reproducir/pausa, frame anterior/siguiente,
 * repetir y tiempo/fps. Botones de 48 dp como mínimo.
 * Textos e iconos en español.
 */
class ForgeTransportBar : public HBoxContainer {
	GDCLASS(ForgeTransportBar, HBoxContainer);

public:
	// Señales conectadas por el dock:
	//  - "play_toggled"  (bool pulsado)
	//  - "step"          (int: -1 frame anterior, +1 frame siguiente)
	//  - "loop_toggled"  (bool activado)

private:
	Button *btn_frame_prev = nullptr;
	Button *btn_play = nullptr;
	Button *btn_frame_next = nullptr;
	Button *btn_loop = nullptr;
	Label *lbl_time = nullptr;
	Label *lbl_fps = nullptr;

	void _on_play_pressed();
	void _on_prev_pressed();
	void _on_next_pressed();
	void _on_loop_pressed();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void set_playing(bool p_playing);
	void set_loop(bool p_loop);
	void set_time_text(const String &p_text);
	void set_fps_text(const String &p_text);

	ForgeTransportBar();
};
