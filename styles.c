#include "styles.h"
#include "images.h"
#include "fonts.h"

#include "ui.h"
#include "screens.h"

//
// Style: str_arc_ind
//

void init_style_str_arc_ind_MAIN_DEFAULT(lv_style_t *style) {
    lv_style_set_arc_color(style, lv_color_hex(0xffaeb2b9));
    lv_style_set_arc_width(style, 30);
    lv_style_set_arc_rounded(style, false);
};

lv_style_t *get_style_str_arc_ind_MAIN_DEFAULT() {
    static lv_style_t *style;
    if (!style) {
        style = lv_mem_alloc(sizeof(lv_style_t));
        lv_style_init(style);
        init_style_str_arc_ind_MAIN_DEFAULT(style);
    }
    return style;
};

void init_style_str_arc_ind_INDICATOR_DEFAULT(lv_style_t *style) {
    lv_style_set_arc_width(style, 30);
    lv_style_set_arc_rounded(style, false);
    lv_style_set_arc_color(style, lv_color_hex(0xff15c9d7));
};

lv_style_t *get_style_str_arc_ind_INDICATOR_DEFAULT() {
    static lv_style_t *style;
    if (!style) {
        style = lv_mem_alloc(sizeof(lv_style_t));
        lv_style_init(style);
        init_style_str_arc_ind_INDICATOR_DEFAULT(style);
    }
    return style;
};

void init_style_str_arc_ind_KNOB_DEFAULT(lv_style_t *style) {
    lv_style_set_bg_color(style, lv_color_hex(0xff0080b5));
    lv_style_set_bg_opa(style, 0);
};

lv_style_t *get_style_str_arc_ind_KNOB_DEFAULT() {
    static lv_style_t *style;
    if (!style) {
        style = lv_mem_alloc(sizeof(lv_style_t));
        lv_style_init(style);
        init_style_str_arc_ind_KNOB_DEFAULT(style);
    }
    return style;
};

void add_style_str_arc_ind(lv_obj_t *obj) {
    (void)obj;
    lv_obj_add_style(obj, get_style_str_arc_ind_MAIN_DEFAULT(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_style(obj, get_style_str_arc_ind_INDICATOR_DEFAULT(), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_add_style(obj, get_style_str_arc_ind_KNOB_DEFAULT(), LV_PART_KNOB | LV_STATE_DEFAULT);
};

void remove_style_str_arc_ind(lv_obj_t *obj) {
    (void)obj;
    lv_obj_remove_style(obj, get_style_str_arc_ind_MAIN_DEFAULT(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_remove_style(obj, get_style_str_arc_ind_INDICATOR_DEFAULT(), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_remove_style(obj, get_style_str_arc_ind_KNOB_DEFAULT(), LV_PART_KNOB | LV_STATE_DEFAULT);
};

//
//
//

void add_style(lv_obj_t *obj, int32_t styleIndex) {
    typedef void (*AddStyleFunc)(lv_obj_t *obj);
    static const AddStyleFunc add_style_funcs[] = {
        add_style_str_arc_ind,
    };
    add_style_funcs[styleIndex](obj);
}

void remove_style(lv_obj_t *obj, int32_t styleIndex) {
    typedef void (*RemoveStyleFunc)(lv_obj_t *obj);
    static const RemoveStyleFunc remove_style_funcs[] = {
        remove_style_str_arc_ind,
    };
    remove_style_funcs[styleIndex](obj);
}

