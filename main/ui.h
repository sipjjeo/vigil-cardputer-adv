#ifndef VIGIL_UI_H
#define VIGIL_UI_H
#include "input.h"

void ui_init(void);
void ui_pump(void);
void ui_key(const vkey_t *k);
void ui_force_rebuild(void);
int ui_wants_exit(void);
void ui_on_login_ok(void (*cb)(void));
void ui_show_view(int v);
#endif