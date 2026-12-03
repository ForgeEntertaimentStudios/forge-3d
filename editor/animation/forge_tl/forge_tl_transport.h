#pragma once

#include "scene/gui/box_container.h"

class Animation;

/**
 * ForgeTLTransport — Fase táctil estilo Blender.
 *
 * Barra superior: reproducir/pausa, salto al inicio/final, frame anterior y
 * siguiente, repetir, y lectura de tiempo (fotograma) y fps.
 * Botones de 48 dp como mínimo, textos en español.
 *
 * Señales:
 *  - "play_toggled"(bool)
 *  - "step"(int)         -1 anterior, +1 siguiente
 *  - "jump"(int)         -1 inicio, +1 final
 *  - "loop_toggled"(bool)
 */
class ForgeTLTransport : public HBoxContainer {
	GDCLASS(ForgeTLTransport, HBoxContainer);

private:
	Button *btn_jump_start = nullptr;
	Button *btn_prev = nullptr;
	Button *btn_play = nullptr;
	Button *btn_next = nullptr;
	Button *btn_jump_end = nullptr;
	Button *btn_loop = nullptr;
	Label *lbl_frame = nullptr;
	Label *lbl_fps = nullptr;

	void _on_play();
	void _on_prev();
	void _on_next();
	void _on_jump_start();
	void _on_jump_end();
	void _on_loop();

protected:
	static void _bind_methods();

public:
	void set_playing(bool p_playing);
	void set_loop(bool p_loop);
	void set_frame_text(const String &p_text);
	void set_fps_text(const String &p_text);

	ForgeTLTransport();
};

class Button;
class Label;
