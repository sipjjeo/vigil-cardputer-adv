#ifndef VIGIL_CFG_H
#define VIGIL_CFG_H
#include <stddef.h>
typedef struct {
    char host[160];
    char user[40];
    char token[1024];
    int insecure;
    int have_creds;
    int demo;
    int font_size;   /* 0=small(11px) 1=normal(12px, default) 2=large(14px) */
} cfg_t;
extern cfg_t g_cfg;
void cfg_load(void);
void cfg_save(void);
void cfg_set_default_host(void);
int cfg_demo_flag(void);
void cfg_toggle_demo(void);
#endif
