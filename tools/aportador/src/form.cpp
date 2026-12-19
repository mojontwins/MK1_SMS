// form.cpp - Ver form.h.
// Copyleft 2026 The Mojon Twins

#include "form.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Return_Button.H>
#include <FL/Fl_Window.H>
#include <FL/fl_ask.H>

#include <cstdio>
#include <cstdlib>

bool runForm (const std::string &title, std::vector<FormField> &fields, const std::string &intro) {
	return runFormEx (title, fields, intro, "") == 1;
}

// Lee un número del campo: decimal, o hexadecimal si el campo es hex
static bool parseField (const FormField &f, const char *v, int &n) {
	char *e = nullptr;
	while (*v == ' ') v ++;
	if (!*v) return false;
	n = (int) strtol (v, &e, f.hex ? 16 : 10);
	while (e && *e == ' ') e ++;
	return e && !*e;
}

int runFormEx (const std::string &title, std::vector<FormField> &fields, const std::string &intro, const std::string &extra) {
	const int W = 420, LW = 190, RH = 26, M = 12;
	int introH = intro.empty () ? 0 : 20 * (1 + (int) (intro.size () / 60));
	int h = M + introH;
	for (auto &f : fields) h += RH + 6 + (f.help.empty () ? 0 : 16);
	h += 44;
	Fl_Window win (W, h, title.c_str ());
	win.set_modal ();
	int y = M;
	if (!intro.empty ()) {
		Fl_Box *b = new Fl_Box (M, y, W - 2 * M, introH);
		b->copy_label (intro.c_str ());
		b->align (FL_ALIGN_INSIDE | FL_ALIGN_LEFT | FL_ALIGN_TOP | FL_ALIGN_WRAP);
		y += introH;
	}
	std::vector<Fl_Widget *> ws;
	for (auto &f : fields) {
		Fl_Widget *w = nullptr;
		switch (f.kind) {
			case FormField::Int: {
				Fl_Input *i = f.hex ? new Fl_Input (M + LW, y, 90, RH) : new Fl_Int_Input (M + LW, y, 90, RH);
				char b [16];
				snprintf (b, sizeof b, f.hex ? "%X" : "%d", f.ival);
				i->value (b);
				w = i; break;
			}
			case FormField::Text: {
				Fl_Input *i = new Fl_Input (M + LW, y, W - 2 * M - LW, RH);
				i->value (f.sval.c_str ());
				w = i; break;
			}
			case FormField::Check: {
				Fl_Check_Button *c = new Fl_Check_Button (M + LW, y, W - 2 * M - LW, RH);
				c->value (f.ival);
				w = c; break;
			}
			case FormField::Choice: {
				Fl_Choice *c = new Fl_Choice (M + LW, y, W - 2 * M - LW, RH);
				for (auto &o : f.options) c->add (o.c_str ());
				c->value (f.ival);
				w = c; break;
			}
		}
		Fl_Box *l = new Fl_Box (M, y, LW - 8, RH);
		l->copy_label (f.label.c_str ());
		l->align (FL_ALIGN_INSIDE | FL_ALIGN_RIGHT);
		y += RH + 6;
		if (!f.help.empty ()) {
			Fl_Box *hb = new Fl_Box (M + LW, y - 4, W - 2 * M - LW, 16);
			hb->copy_label (f.help.c_str ());
			hb->labelsize (11);
			hb->labelcolor (fl_rgb_color (100, 100, 100));
			hb->align (FL_ALIGN_INSIDE | FL_ALIGN_LEFT);
			y += 16;
		}
		ws.push_back (w);
	}
	y += 6;
	Fl_Return_Button ok (W - M - 200, y, 95, 28, "Aceptar");
	Fl_Button cancel (W - M - 95, y, 95, 28, "Cancelar");
	int result = 0;
	ok.callback ([] (Fl_Widget *, void *r) { *(int *) r = 1; }, &result);
	cancel.callback ([] (Fl_Widget *, void *r) { *(int *) r = 2; }, &result);
	win.callback ([] (Fl_Widget *, void *r) { *(int *) r = 2; }, &result);
	Fl_Button *ex = nullptr;
	if (!extra.empty ()) {
		ex = new Fl_Button (M, y, 95, 28);
		ex->copy_label (extra.c_str ());
		ex->callback ([] (Fl_Widget *, void *r) { *(int *) r = 3; }, &result);
	}
	win.end ();
	// Centrado sobre la ventana principal
	if (Fl_Window *main = Fl::first_window ())
		win.position (main->x () + (main->w () - W) / 2, main->y () + (main->h () - h) / 3);
	win.show ();
	// El cursor, en el primer campo
	if (!ws.empty () && fields [0].kind != FormField::Check) ws [0]->take_focus ();
	for (;;) {
		result = 0;
		while (!result && win.shown ()) Fl::wait ();
		if (result == 3) return 2;
		if (result != 1) return 0;
		// Comprobar los números
		bool good = true;
		for (size_t i = 0; i < fields.size () && good; i ++) {
			FormField &f = fields [i];
			if (f.kind != FormField::Int) continue;
			int n = 0;
			if (!parseField (f, ((Fl_Input *) ws [i])->value (), n) || n < f.minv || n > f.maxv) {
				if (f.hex) fl_alert ("%s: tiene que ser un número hexadecimal entre %X y %X.", f.label.c_str (), f.minv, f.maxv);
				else fl_alert ("%s: tiene que estar entre %d y %d.", f.label.c_str (), f.minv, f.maxv);
				good = false;
			}
		}
		if (good) break;
	}
	for (size_t i = 0; i < fields.size (); i ++) {
		FormField &f = fields [i];
		switch (f.kind) {
			case FormField::Int: parseField (f, ((Fl_Input *) ws [i])->value (), f.ival); break;
			case FormField::Text: f.sval = ((Fl_Input *) ws [i])->value (); break;
			case FormField::Check: f.ival = ((Fl_Check_Button *) ws [i])->value (); break;
			case FormField::Choice: f.ival = ((Fl_Choice *) ws [i])->value (); break;
		}
	}
	return 1;
}
