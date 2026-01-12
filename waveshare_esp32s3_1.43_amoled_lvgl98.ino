// Waveshare ESP32-S3-Touch-AMOLED-1.43 Surface Level (LVGL8)
// Converted from LVGL9 → LVGL8.4.0

#define LV_CONF_INCLUDE_SIMPLE

//#define USE_BUILT_IN_SURFACE_LEVEL_EXAMPLE

#include <lvgl.h>
#include "amoled.h"
#include "FT3168.h"
#include "qmi8658c.h"
#include "ui.h"
#include "vars.h"

Amoled amoled;
uint32_t lastupdate=0;
// LVGL 8.4.0 draw buffer
static lv_disp_draw_buf_t disp_buf;
static lv_color_t *lvgl_buf1 = nullptr;
static lv_color_t *lvgl_buf2 = nullptr;

#ifdef USE_BUILT_IN_SURFACE_LEVEL_EXAMPLE
#define TARGET_THRESHOLD_PX 20
#define READ_SAMPLE_INTERVAL_MS 50
#define MOVE_BUBBLE_INTERVAL_MS 100

typedef struct {
    float ax, ay, az;
    float gx, gy, gz;
    float temp;
} ImuData;

volatile ImuData g_imu;

extern lv_obj_t *uic_bubble;
extern lv_obj_t *uic_target_on;
extern lv_obj_t *uic_target_off;
extern lv_obj_t *uic_Label_x;
extern lv_obj_t *uic_Label_y;
#endif

// Forward declarations
static void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p);
static void lvgl_touchpad_read(lv_indev_drv_t *drv, lv_indev_data_t *data);
static void rounder_cb(lv_disp_drv_t *disp_drv, lv_area_t *area);

#ifdef USE_BUILT_IN_SURFACE_LEVEL_EXAMPLE
static void imu_task(void *arg);
void move_bubble(lv_timer_t *timer);
#endif

void setup()
{
    Serial.begin(115200);
    delay(4000);

    Serial.println("Touch screen initialization");
    Touch_Init();

    Serial.println("QMI8658 IMU initialization");
    qmi8658_init();
    delay(1000);

    Serial.println("Amoled display initialization");
    if (!amoled.begin()) {
        Serial.println("Display initialization failed!");
        while (true) {}
    }

    Serial.printf("Display controller name is %s (id=%d)\n", amoled.name(), amoled.ID());

    // LVGL init
    Serial.println("LVGL initialization");
    lv_init();

    // Allocate buffers
    Serial.println("LVGL buffers allocation");
    size_t buf_size = DISPLAY_WIDTH * DISPLAY_HEIGHT/10;

lvgl_buf1 = (lv_color_t *)heap_caps_malloc(buf_size * sizeof(lv_color_t),
                                           MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
lvgl_buf2 = (lv_color_t *)heap_caps_malloc(buf_size * sizeof(lv_color_t),
                                           MALLOC_CAP_DMA | MALLOC_CAP_8BIT);


    if (!lvgl_buf1 || !lvgl_buf2) {
        Serial.println("LVGL buffer allocation failed!");
        while (true) {}
    }

    // LVGL 8.4.0 buffer init
    lv_disp_draw_buf_init(&disp_buf, lvgl_buf1, lvgl_buf2, buf_size);

    // Display driver
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);

    disp_drv.hor_res = DISPLAY_WIDTH;
    disp_drv.ver_res = DISPLAY_HEIGHT;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &disp_buf;
    disp_drv.rounder_cb = rounder_cb;

    lv_disp_drv_register(&disp_drv);

    // Touch input driver
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);

    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = lvgl_touchpad_read;

    lv_indev_drv_register(&indev_drv);

#if LV_USE_LOG
    lv_log_register_print_cb([](lv_log_level_t level, const char *buf) {
        (void) level;
        Serial.println(buf);
        Serial.flush();
    });
#endif

#ifdef USE_BUILT_IN_SURFACE_LEVEL_EXAMPLE
    ui_init();
    xTaskCreatePinnedToCore(imu_task, "imu", 4096, NULL, 2, NULL, 0);
    lv_timer_create(move_bubble, MOVE_BUBBLE_INTERVAL_MS, NULL);
#else
    ui_init();
    set_var_ctemp(20);


#endif
}


void loop() {
    lv_timer_handler();
    ui_tick();

    static int v = 0;
    v = (v + 1) % 135;
    set_var_ctemp(v);

    delay(5);
}


// Touch driver
static void lvgl_touchpad_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void) drv;

    uint16_t tp_x = 0, tp_y = 0;
    uint8_t win = getTouch(&tp_x, &tp_y);

    if (win) {
        data->point.x = tp_x;
        data->point.y = tp_y;
        data->state = LV_INDEV_STATE_PR;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }
}

// Display flush
static void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
    uint16_t w = area->x2 - area->x1 + 1;
    uint16_t h = area->y2 - area->y1 + 1;

    // Използваме по-простия и безопасен път към панела
    amoled.drawBitmap(area->x1, area->y1, (uint16_t *)color_p, w, h);

    lv_disp_flush_ready(disp);
}


// Rounder callback (LVGL8 version)
static void rounder_cb(lv_disp_drv_t *disp_drv, lv_area_t *area)
{
    (void) disp_drv;

    area->x1 &= ~1;
    area->x2 |= 1;
    area->y1 &= ~1;
    area->y2 |= 1;
}

#ifdef USE_BUILT_IN_SURFACE_LEVEL_EXAMPLE

// IMU task
static void imu_task(void *arg)
{
    (void) arg;

    for (;;) {
        float acc[3], gyro[3];
        qmi8658_read_xyz(acc, gyro);
        float temp = qmi8658_readTemp();

        g_imu.ax = acc[0];
        g_imu.ay = acc[1];
        g_imu.az = acc[2];
        g_imu.gx = gyro[0];
        g_imu.gy = gyro[1];
        g_imu.gz = gyro[2];
        g_imu.temp = temp;

        vTaskDelay(pdMS_TO_TICKS(READ_SAMPLE_INTERVAL_MS));
    }
}

// Bubble movement timer
void move_bubble(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    if (!uic_bubble) return;

    static bool bubble_prepared = false;
    if (!bubble_prepared) {
        lv_obj_set_align(uic_bubble, LV_ALIGN_IN_TOP_LEFT);
        lv_obj_clear_flag(uic_bubble, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(uic_bubble);
        bubble_prepared = true;
    }

    static float sm_ax = 0, sm_ay = 0, sm_az = 0;
    sm_ax += 0.2f * (g_imu.ax - sm_ax);
    sm_ay += 0.2f * (g_imu.ay - sm_ay);
    sm_az += 0.2f * (g_imu.az - sm_az);

    float pitch_deg = (180.0f / 3.1415926f) *
                      atan2f(-sm_ax, sqrtf(sm_ay * sm_ay + sm_az * sm_az));

    float s = (sm_az >= 0.0f) ? 1.0f : -1.0f;
    float roll_deg = (180.0f / 3.1415926f) * atan2f(sm_ay * s, sm_az * s);

    pitch_deg = constrain(pitch_deg, -90, 90);
    roll_deg = constrain(roll_deg, -180, 180);

    lv_obj_t *parent = lv_obj_get_parent(uic_bubble);
    int pw = lv_obj_get_width(parent);
    int ph = lv_obj_get_height(parent);

    if (pw <= 0 || ph <= 0) {
        lv_disp_t *d = lv_disp_get_default();
        pw = lv_disp_get_hor_res(d);
        ph = lv_disp_get_ver_res(d);
    }

    int cx = pw / 2;
    int cy = ph / 2;

    int bw = lv_obj_get_width(uic_bubble);
    int bh = lv_obj_get_height(uic_bubble);
    int br = max(bw, bh) / 2;

    int r_max = min(pw, ph) / 2 - br - 10;
    if (r_max < 0) r_max = 0;

    float px_per_deg = r_max / 45.0f;

    const bool swap_axes = true;
    float used_pitch = swap_axes ? roll_deg : pitch_deg;
    float used_roll  = swap_axes ? pitch_deg : roll_deg;

    float dx = used_roll * px_per_deg;
    float dy = -used_pitch * px_per_deg;

    float rr = sqrtf(dx * dx + dy * dy);
    if (rr > r_max && rr > 0) {
        float k = (float)r_max / rr;
        dx *= k;
        dy *= k;
    }

    int x = (int)((float)cx + dx - bw / 2.0f);
    int y = (int)((float)cy + dy - bh / 2.0f);

    lv_label_set_text_fmt(uic_Label_x, "%.1f°", used_roll);
    lv_label_set_text_fmt(uic_Label_y, "%.1f°", used_pitch);

    lv_obj_set_pos(uic_bubble, x, y);

    if (uic_target_on && uic_target_off) {
        if (rr <= TARGET_THRESHOLD_PX) {
            lv_obj_clear_flag(uic_target_on, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(uic_target_off, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_clear_flag(uic_target_off, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(uic_target_on, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

#endif
