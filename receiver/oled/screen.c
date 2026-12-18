/* Shared-ZMK battery dashboard; SPDX-License-Identifier: MIT */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/logging/log.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <zephyr/sys/util.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

LOG_MODULE_REGISTER(shared_screen, LOG_LEVEL_INF);

#define NKEY 4
#define OLED_ADDR 0x3c
#define POLL_SECONDS 20

static const char *const keyboard_names[NKEY] = {"GLOVE80", "URCHIN", "SWEEP", "SKELETYL"};
struct peer {
    struct bt_conn *conn;
    int keyboard;
    int battery[2];
};
static struct peer peers[CONFIG_BT_MAX_CONN];
K_MUTEX_DEFINE(peer_lock);
K_SEM_DEFINE(wake_poll, 0, 1);
K_SEM_DEFINE(read_done, 0, 1);

/* HOGP is already ready and encrypted before polling; never pair a split half directly. */
void shared_screen_ready(struct bt_conn *conn)
{
    if (!conn) return;
    unsigned int i = bt_conn_index(conn);
    k_mutex_lock(&peer_lock, K_FOREVER);
    struct bt_conn_info info;
    if (!peers[i].conn && !bt_conn_get_info(conn, &info) && info.state == BT_CONN_STATE_CONNECTED) {
        peers[i] = (struct peer){ .conn = bt_conn_ref(conn), .keyboard = -1,
                                 .battery = {-1, -1} };
    }
    k_mutex_unlock(&peer_lock);
    k_sem_give(&wake_poll);
}

void shared_screen_disconnected(struct bt_conn *conn)
{
    unsigned int i = bt_conn_index(conn);
    struct bt_conn *old = NULL;
    k_mutex_lock(&peer_lock, K_FOREVER);
    if (peers[i].conn == conn) {
        old = peers[i].conn;
        memset(&peers[i], 0, sizeof(peers[i]));
    }
    k_mutex_unlock(&peer_lock);
    if (old) bt_conn_unref(old);
    k_sem_give(&wake_poll);
}

/* Exactly one request at a time; params are valid until its terminal callback. */
static struct bt_uuid_16 name_uuid = BT_UUID_INIT_16(0x2a00);
static struct bt_uuid_16 battery_uuid = BT_UUID_INIT_16(0x2a19);
static struct bt_gatt_read_params read_params;
static char read_name[32];
static int read_battery[2], read_count;
static bool reading_name;

static uint8_t read_cb(struct bt_conn *conn, uint8_t err,
                       struct bt_gatt_read_params *params, const void *data, uint16_t len)
{
    ARG_UNUSED(conn);
    ARG_UNUSED(params);
    if (err || !data) {
        k_sem_give(&read_done);
        return BT_GATT_ITER_STOP;
    }
    if (reading_name) {
        size_t n = MIN(len, sizeof(read_name) - 1);
        memcpy(read_name, data, n);
        read_name[n] = '\0';
        k_sem_give(&read_done);
        return BT_GATT_ITER_STOP;
    }
    if (len == 1 && *(const uint8_t *)data <= 100)
        read_battery[read_count] = *(const uint8_t *)data;
    if (++read_count == 2) {
        k_sem_give(&read_done);
        return BT_GATT_ITER_STOP;
    }
    return BT_GATT_ITER_CONTINUE;
}

static int read_uuid(struct bt_conn *conn, bool name)
{
    reading_name = name;
    memset(&read_params, 0, sizeof(read_params));
    read_params.func = read_cb;
    read_params.by_uuid.start_handle = 1;
    read_params.by_uuid.end_handle = 0xffff;
    read_params.by_uuid.uuid = name ? &name_uuid.uuid : &battery_uuid.uuid;
    k_sem_reset(&read_done);
    int rc = bt_gatt_read(conn, &read_params);
    if (!rc) k_sem_take(&read_done, K_FOREVER);
    return rc;
}

static int identify(void)
{
    for (size_t i = 0; read_name[i]; ++i)
        read_name[i] = (char)toupper((unsigned char)read_name[i]);
    for (int i = 0; i < NKEY; ++i)
        if (strstr(read_name, keyboard_names[i])) return i;
    return -1;
}

static void poll_thread(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    while (true) {
        for (unsigned int i = 0; i < ARRAY_SIZE(peers); ++i) {
            struct bt_conn *conn = NULL;
            int keyboard = -1;
            k_mutex_lock(&peer_lock, K_FOREVER);
            if (peers[i].conn) {
                conn = bt_conn_ref(peers[i].conn);
                keyboard = peers[i].keyboard;
            }
            k_mutex_unlock(&peer_lock);
            if (!conn) continue;

            if (keyboard < 0) {
                memset(read_name, 0, sizeof(read_name));
                read_uuid(conn, true);
                keyboard = identify();
                if (keyboard >= 0) LOG_INF("Dashboard identified %s", read_name);
            }
            read_count = 0;
            read_battery[0] = read_battery[1] = -1;
            if (keyboard >= 0) read_uuid(conn, false);

            k_mutex_lock(&peer_lock, K_FOREVER);
            if (peers[i].conn == conn) {
                peers[i].keyboard = keyboard;
                memcpy(peers[i].battery, read_battery, sizeof(read_battery));
            }
            k_mutex_unlock(&peer_lock);
            bt_conn_unref(conn);
        }
        k_sem_take(&wake_poll, K_SECONDS(POLL_SECONDS));
    }
}
K_THREAD_DEFINE(battery_thread, 2048, poll_thread, NULL, NULL, NULL, 8, 0, 1000);

/* Small, original 5 x 7 monochrome font (columns, LSB at top). */
static const uint8_t letters[26][5] = {
    {0x7e,0x11,0x11,0x11,0x7e}, {0x7f,0x49,0x49,0x49,0x36},
    {0x3e,0x41,0x41,0x41,0x22}, {0x7f,0x41,0x41,0x22,0x1c},
    {0x7f,0x49,0x49,0x49,0x41}, {0x7f,0x09,0x09,0x09,0x01},
    {0x3e,0x41,0x49,0x49,0x7a}, {0x7f,0x08,0x08,0x08,0x7f},
    {0x00,0x41,0x7f,0x41,0x00}, {0x20,0x40,0x41,0x3f,0x01},
    {0x7f,0x08,0x14,0x22,0x41}, {0x7f,0x40,0x40,0x40,0x40},
    {0x7f,0x02,0x0c,0x02,0x7f}, {0x7f,0x04,0x08,0x10,0x7f},
    {0x3e,0x41,0x41,0x41,0x3e}, {0x7f,0x09,0x09,0x09,0x06},
    {0x3e,0x41,0x51,0x21,0x5e}, {0x7f,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7f,0x01,0x01},
    {0x3f,0x40,0x40,0x40,0x3f}, {0x1f,0x20,0x40,0x20,0x1f},
    {0x3f,0x40,0x38,0x40,0x3f}, {0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43},
};
static const uint8_t digits[10][5] = {
    {0x3e,0x51,0x49,0x45,0x3e}, {0x00,0x42,0x7f,0x40,0x00},
    {0x62,0x51,0x49,0x49,0x46}, {0x22,0x41,0x49,0x49,0x36},
    {0x18,0x14,0x12,0x7f,0x10}, {0x2f,0x49,0x49,0x49,0x31},
    {0x3e,0x49,0x49,0x49,0x32}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x26,0x49,0x49,0x49,0x3e},
};
static const uint8_t blank[5] = {0}, dash[5] = {8,8,8,8,8},
    plus[5] = {8,8,0x3e,8,8}, percent[5] = {0x63,0x13,8,0x64,0x63},
    dot[5] = {0,0x60,0x60,0,0}, colon[5] = {0,0x36,0x36,0,0};
static uint8_t frame[8][128], last_frame[8][128];
static const struct device *const i2c = DEVICE_DT_GET(DT_NODELABEL(i2c0));

static void row(unsigned int page, const char *s)
{
    for (unsigned int col = 0; *s && col + 5 < 128; col += 6, ++s) {
        const uint8_t *glyph = blank;
        if (*s >= 'A' && *s <= 'Z') glyph = letters[*s - 'A'];
        else if (*s >= '0' && *s <= '9') glyph = digits[*s - '0'];
        else if (*s == '-') glyph = dash;
        else if (*s == '+') glyph = plus;
        else if (*s == '%') glyph = percent;
        else if (*s == '.') glyph = dot;
        else if (*s == ':') glyph = colon;
        memcpy(&frame[page][col], glyph, 5);
    }
}

static int oled_init(void)
{
    /* SSD1306, 128x64, internal charge pump, page addressing. */
    static const uint8_t init[] = {
        0x00, 0xae, 0xd5, 0x80, 0xa8, 0x3f, 0xd3, 0x00, 0x40,
        0x8d, 0x14, 0x20, 0x02, 0xa1, 0xc8, 0xda, 0x12,
        0x81, 0x7f, 0xd9, 0xf1, 0xdb, 0x40, 0xa4, 0xa6, 0xaf
    };
    if (!device_is_ready(i2c)) return -ENODEV;
    return i2c_write(i2c, init, sizeof(init), OLED_ADDR);
}

static int oled_flush(void)
{
    uint8_t buf[129];
    buf[0] = 0x40;
    for (unsigned int p = 0; p < 8; ++p) {
        uint8_t cmd[] = {0x00, (uint8_t)(0xb0 | p), 0x00, 0x10};
        int rc = i2c_write(i2c, cmd, sizeof(cmd), OLED_ADDR);
        if (rc) return rc;
        memcpy(buf + 1, frame[p], 128);
        rc = i2c_write(i2c, buf, sizeof(buf), OLED_ADDR);
        if (rc) return rc;
    }
    return 0;
}

static void format_battery(char out[5], int value)
{
    if (value < 0) strcpy(out, "--");
    else snprintf(out, 5, "%d%%", value);
}

static void draw(void)
{
    bool online[NKEY] = {false};
    int batteries[NKEY][2] = {{-1,-1},{-1,-1},{-1,-1},{-1,-1}};
    unsigned int known = 0, unknown = 0;
    k_mutex_lock(&peer_lock, K_FOREVER);
    for (unsigned int i = 0; i < ARRAY_SIZE(peers); ++i) {
        if (!peers[i].conn) continue;
        int k = peers[i].keyboard;
        if (k < 0) {
            ++unknown;
            continue;
        }
        if (!online[k]) ++known;
        online[k] = true;
        memcpy(batteries[k], peers[i].battery, sizeof(batteries[k]));
    }
    k_mutex_unlock(&peer_lock);
    memset(frame, 0, sizeof(frame));
    row(0, "SHARED ZMK");
    memset(frame[1], 0x01, 128);
    row(2, "KEYBOARD     B1   B2");
    for (int k = 0; k < NKEY; ++k) {
        char one[5], two[5], line[22];
        format_battery(one, batteries[k][0]);
        format_battery(two, batteries[k][1]);
        snprintf(line, sizeof(line), "%-8s %c %4s %4s", keyboard_names[k],
                 online[k] ? '+' : '-', one, two);
        row(3 + k, line);
    }
    char status[22];
    if (unknown) snprintf(status, sizeof(status), "%u ONLINE + %u OTHER", known, unknown);
    else snprintf(status, sizeof(status), "%u OF 4 ONLINE", known);
    row(7, status);
}

static void display_thread(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    bool ready = false, first = true;
    while (true) {
        if (!ready) {
            ready = (oled_init() == 0);
            first = true;
            if (!ready) {
                k_sleep(K_SECONDS(5));
                continue;
            }
        }
        draw();
        if (first || memcmp(frame, last_frame, sizeof(frame))) {
            if (oled_flush()) {
                ready = false;
            } else {
                memcpy(last_frame, frame, sizeof(frame));
                first = false;
            }
        }
        k_sleep(K_SECONDS(1));
    }
}
K_THREAD_DEFINE(oled_thread, 1536, display_thread, NULL, NULL, NULL, 9, 0, 1000);
