#ifndef EEZ_LVGL_UI_STYLES_H
#define EEZ_LVGL_UI_STYLES_H

#include <lvgl/lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Style: str_arc_ind
lv_style_t *get_style_str_arc_ind_MAIN_DEFAULT();
lv_style_t *get_style_str_arc_ind_INDICATOR_DEFAULT();
lv_style_t *get_style_str_arc_ind_KNOB_DEFAULT();
void add_style_str_arc_ind(lv_obj_t *obj);
void remove_style_str_arc_ind(lv_obj_t *obj);



#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_STYLES_H*/