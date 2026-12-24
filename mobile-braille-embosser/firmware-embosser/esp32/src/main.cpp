/*
 * The ESP32-S3's own part: pins, flash, USB, Wi-Fi, and the web page. What the
 * buttons, pulses, and jobs do is in emboss_station.c, which has tests.
 *
 * Two tasks. The station task runs every 5 ms and keeps the heartbeat going.
 * loop() does everything that may be slow. They share only `station`, the
 * network name, and the address, under `lock`.
 */

#include <Arduino.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <USB.h>
#include <USBCDC.h>
#include <WebServer.h>
#include <WiFi.h>
#include <driver/uart.h>
#include <esp32-hal-tinyusb.h>
#include <esp_partition.h>
#include <esp_task_wdt.h>
#include <tusb.h>

extern "C" {
#include "emboss_inbox.h"
#include "emboss_spool.h"
#include "emboss_station.h"
}
#include "page.h"

/* Proposed for an ESP32-S3-DevKitC-1. None of these matters while it starts up. */
static const int PIN_PAPER = 4;
static const int PIN_INFO = 5;
static const int PIN_GO = 6;
static const int PIN_BEEPER = 7;
static const int PIN_PULSE_PAD = 15;
static const int PIN_LINK_TX = 17; /* to the Spider's RX, PA10 */
static const int PIN_LINK_RX = 18; /* from the Spider's TX, PA9 */

static const uart_port_t LINK = UART_NUM_1;
static const char HOST_NAME[] = "braillatron";
static const uint16_t RAW_PORT = 9100; /* the usual port for plain printing */
static const uint32_t RAW_SILENCE_MS = 30000;

static SemaphoreHandle_t lock;
static emboss_station station;
static char shared_name[33];
static char shared_address[46];

static emboss_spool spool;
static const esp_partition_t *partition;
static emboss_inbox inbox;

class Hold {
public:
    Hold() { xSemaphoreTake(lock, portMAX_DELAY); }
    ~Hold() { xSemaphoreGive(lock); }
};

static uint64_t now_ms(void *)
{
    return (uint64_t)esp_timer_get_time() / 1000u;
}

/* ------------------------------------------------------------------ flash */

static int flash_read(void *, uint32_t at, void *data, size_t len)
{
    return esp_partition_read(partition, at, data, len) == ESP_OK;
}

static int flash_write(void *, uint32_t at, const void *data, size_t len)
{
    return esp_partition_write(partition, at, data, len) == ESP_OK;
}

static int flash_erase(void *, uint32_t at)
{
    return esp_partition_erase_range(partition, at, EMBOSS_SECTOR) == ESP_OK;
}

/* ------------------------------------------------------------ USB, or not */

#ifdef EMBOSS_EMULATOR

/* Byte 1 to 3 presses Paper, Go, or Info; 4 to 6 lets go. */
static volatile bool fake_button[EMBOSS_BUTTONS];

static void usb_begin()
{
    Serial.setRxBufferSize(8192);
    Serial.begin(115200);
}

static size_t usb_read(uint8_t *data, size_t len)
{
    size_t n = 0;

    while (n < len && Serial.available()) {
        int c = Serial.read();

        if (c >= 1 && c <= 6) {
            fake_button[(c - 1) % 3] = c <= 3;
        } else {
            data[n++] = (uint8_t)c;
        }
    }
    return n;
}

static void usb_say(const char *text)
{
    Serial.print(text);
}

static void usb_update() {}

static int read_button(void *, emboss_button which)
{
    return fake_button[which];
}

#else

static USBCDC usb;

/*
 * Arduino's version of this copies what came into a queue, and throws away what
 * does not fit. Doing nothing leaves it in TinyUSB. When that is full the chip
 * makes the computer wait, so no cell is ever lost.
 */
extern "C" void __wrap_tud_cdc_rx_cb(uint8_t) {}

static void usb_begin()
{
    usb.enableReboot(false); /* or opening a serial program could restart it */
    usb.setTxTimeoutMs(20);
    usb.begin();
    USB.manufacturerName("Braillatron");
    USB.productName("Braillatron embosser");
    USB.begin();
}

static size_t usb_read(uint8_t *data, size_t len)
{
    return tud_cdc_n_available(0) > 0 ? tud_cdc_n_read(0, data, len) : 0;
}

static void usb_say(const char *text)
{
    usb.write((const uint8_t *)text, strlen(text));
}

static void usb_update()
{
    usb_persist_restart(RESTART_BOOTLOADER);
}

static int read_button(void *, emboss_button which)
{
    static const int pin[EMBOSS_BUTTONS] = {PIN_PAPER, PIN_GO, PIN_INFO};

    return digitalRead(pin[which]) == LOW;
}

#endif

/* ------------------------------------------------------------ the station */

static void signal_on(void *, int on)
{
    digitalWrite(PIN_BEEPER, on ? HIGH : LOW);
    digitalWrite(PIN_PULSE_PAD, on ? HIGH : LOW);
}

static size_t link_read(void *, uint8_t *data, size_t len)
{
    int n = uart_read_bytes(LINK, data, len, 0);

    return n > 0 ? (size_t)n : 0;
}

static void link_write(void *, const uint8_t *data, size_t len)
{
    (void)uart_write_bytes(LINK, data, len);
}

static size_t file_read(void *, uint32_t at, uint8_t *data, size_t len)
{
    return emboss_spool_read(&spool, at, data, len);
}

static void network(void *, char *name, size_t name_len, char *address, size_t address_len)
{
    strlcpy(name, shared_name, name_len); /* called with the lock held */
    strlcpy(address, shared_address, address_len);
}

static void station_task(void *)
{
    TickType_t woke = xTaskGetTickCount();

    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
    for (;;) {
        {
            Hold hold;
            emboss_station_run(&station);
        }
        (void)esp_task_wdt_reset();
        vTaskDelayUntil(&woke, pdMS_TO_TICKS(5));
    }
}

static bool station_free()
{
    Hold hold;
    return emboss_station_free(&station);
}

/* -------------------------------------------------- one file at a time */

static emboss_file_check check;
static bool file_whole;

static bool file_open()
{
    {
        Hold hold;
        if (!emboss_station_receive(&station)) {
            return false;
        }
    }
    emboss_spool_start(&spool);
    emboss_file_check_init(&check);
    file_whole = true;
    return true;
}

static bool file_data(const uint8_t *data, size_t len)
{
    if (!file_whole || !emboss_file_check_feed(&check, data, len)) {
        return false;
    }
    file_whole = emboss_spool_write(&spool, data, len) != 0;
    return file_whole;
}

/* Says what happened, in words for a person. `arrived` is false if it was cut short. */
static const char *file_close(bool arrived, int *code)
{
    bool good = arrived && file_whole && !check.wrong && check.braille;
    bool kept;

    {
        Hold hold;
        kept = emboss_station_received(&station, good ? spool.length : 0) != 0;
    }
    if (!arrived) {
        *code = 400;
        return "Not printed. The file did not arrive in one piece.";
    }
    if (check.wrong) {
        *code = 415;
        return "Not printed. That is not a braille file. Send a .brf file.";
    }
    if (!check.braille) {
        *code = 400;
        return "Not printed. There is nothing in that file.";
    }
    if (!file_whole) {
        *code = 413;
        return "Not printed. The file is too big, or it could not be stored.";
    }
    if (!kept) {
        *code = 409;
        return "Not printed. The job was cancelled on the embosser.";
    }
    *code = 200;
    return "Sent. If the embosser is ready, it will start in a moment. If it is stopped, press Go "
           "on it.";
}

/* --------------------------------------------------------------- settings */

/* One line for a person. It must start this way: see emboss_inbox.h. */
static void answer(const char *words, const char *more = "")
{
    char line[200];

    if (snprintf(line, sizeof line, EMBOSS_ANSWER_PREFIX " %s%s\r\n", words, more) > 0) {
        usb_say(line);
    }
}

static void join()
{
    Preferences saved;
    String name;
    String password;

    if (saved.begin("wifi", true)) {
        name = saved.getString("name", "");
        password = saved.getString("password", "");
        saved.end();
    }
    {
        Hold hold;
        strlcpy(shared_name, name.c_str(), sizeof shared_name);
        shared_address[0] = '\0';
    }
    WiFi.disconnect();
    if (name.length() == 0) {
        WiFi.mode(WIFI_OFF);
        return;
    }
    WiFi.persistent(false);
    WiFi.setHostname(HOST_NAME);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(name.c_str(), password.length() > 0 ? password.c_str() : NULL);
}

static void save(const char *key, const char *value)
{
    Preferences saved;

    if (!saved.begin("wifi", false)) {
        answer("Not saved. The memory did not open.");
        return;
    }
    if (strcmp(key, "name") == 0) {
        (void)saved.remove("password"); /* it belonged to the old network */
    }
    if (saved.putString(key, value) != strlen(value)) {
        answer("Not saved. The memory did not take it.");
    }
    saved.end();
}

static void say_info()
{
    char name[sizeof shared_name];
    char address[sizeof shared_address];
    const char *words;

    {
        Hold hold;
        strlcpy(name, shared_name, sizeof name);
        strlcpy(address, shared_address, sizeof address);
        words = emboss_station_words(&station);
    }
    answer("Version " EMBOSS_VERSION);
    answer(words);
    answer("Network: ", name[0] != '\0' ? name : "none set");
    if (address[0] != '\0') {
        answer("Web page: http://braillatron.local or http://", address);
    } else if (name[0] != '\0') {
        answer("Not connected to it. Check the name, the password, and that it is a 2.4 GHz network.");
    }
}

/* The password is never shown again, here or anywhere else. */
static void setting(void *, const char *line)
{
    if (strcmp(line, "info") == 0) {
        say_info();
    } else if (strncmp(line, "network ", 8) == 0 && strlen(line + 8) <= 32) {
        save("name", line + 8);
        join();
        answer("Network name saved. If it has a password, type BRFSET password, a space, and the "
                "password.");
    } else if (strncmp(line, "password ", 9) == 0 && strlen(line + 9) >= 8 &&
               strlen(line + 9) <= 63) {
        save("password", line + 9);
        join();
        answer("Password saved. Wait 10 seconds, then type BRFSET info.");
    } else if (strcmp(line, "forget") == 0) {
        Preferences saved;

        if (saved.begin("wifi", false)) {
            (void)saved.clear();
            saved.end();
        }
        join();
        answer("The network name and password are forgotten. Wi-Fi is off.");
    } else if (strcmp(line, "update") == 0) {
        if (!station_free()) {
            answer("Not now. A job is under way.");
            return;
        }
        answer("Ready for new firmware. Switch the embosser off and on to go back.");
        delay(200);
        usb_update();
    } else {
        answer("Braillatron embosser. Type one of these, then Enter.");
        answer("BRFSET info - how it is, and its web address");
        answer("BRFSET network NAME - the Wi-Fi network to join");
        answer("BRFSET password PASSWORD - its password, 8 to 63 characters");
        answer("BRFSET forget - forgets the network and turns Wi-Fi off");
        answer("BRFSET update - gets ready for new firmware");
        answer("Anything else that is sent here is printed as braille.");
    }
}

/* --------------------------------------------------------------- over USB */

static int inbox_open(void *)
{
    return file_open();
}

static void inbox_data(void *, const uint8_t *data, size_t len)
{
    (void)file_data(data, len);
}

static void inbox_close(void *)
{
    int code;

    answer(file_close(true, &code));
}

static void run_usb()
{
    static uint8_t data[512];
    static size_t have;
    static size_t used;
    int i;

    for (i = 0; i < 16; i++) {
        if (used == have) {
            used = 0;
            have = usb_read(data, sizeof data);
        }
        if (used == have) {
            break;
        }
        used += emboss_inbox_feed(&inbox, data + used, have - used, now_ms(NULL));
        if (used < have) {
            break; /* a job is under way. The computer waits. */
        }
    }
    emboss_inbox_poll(&inbox, now_ms(NULL));
}

/* One BRFSTAT line each time the state changes. */
static void run_brfstat()
{
    static char last[40];
    char line[40];
    braillatron_fault_reason fault;
    braillatron_job_state state;

    if (emboss_inbox_receiving(&inbox)) {
        return;
    }
    {
        Hold hold;
        state = emboss_station_state(&station, &fault);
    }
    if (braillatron_print_status_line(line, sizeof line, state, fault) > 0 &&
        strcmp(line, last) != 0) {
        strlcpy(last, line, sizeof last);
        usb_say(line);
    }
}

/* ------------------------------------------------------------- over Wi-Fi */

static WebServer server(80);
static WiFiServer raw_server(RAW_PORT);
static WiFiClient raw;
static bool raw_file;
static uint32_t raw_at;

/*
 * Other web sites that someone has open must not be able to print here. Their
 * pages cannot send this header, and cannot pretend to be this host.
 */
static bool from_our_page()
{
    String host = server.hostHeader();
    int colon = host.indexOf(':');

    if (colon >= 0) {
        host = host.substring(0, colon);
    }
    host.toLowerCase();
    return server.header("X-Braillatron") == "1" &&
           (host == WiFi.localIP().toString() ||
            (host.startsWith(HOST_NAME) && host.endsWith(".local")));
}

class PrintHandler : public RequestHandler {
public:
    bool canHandle(HTTPMethod method, String uri) override
    {
        return method == HTTP_POST && uri == "/print";
    }
    bool canRaw(String uri) override { return uri == "/print"; }
    void raw(WebServer &, String, HTTPRaw &part) override
    {
        switch (part.status) {
        case RAW_START:
            open = false;
            if (!from_our_page()) {
                code = 403;
                words = "Not printed. Use the embosser's own web page.";
            } else if (server.header("Content-Length").toInt() > (long)EMBOSS_FILE_MAX) {
                code = 413;
                words = "Not printed. The file is bigger than 2 MB.";
            } else if (!file_open()) {
                code = 409;
                words = "Not printed. The embosser is busy with another job. Try again when it is "
                        "finished.";
            } else {
                open = true;
            }
            break;
        case RAW_WRITE:
            if (open) {
                (void)file_data(part.buf, part.currentSize);
            }
            break;
        default:
            if (open) {
                words = file_close(part.status == RAW_END, &code);
                open = false;
            }
            break;
        }
    }
    bool handle(WebServer &, HTTPMethod method, String uri) override
    {
        if (!canHandle(method, uri)) {
            return false;
        }
        server.send(code, "text/plain; charset=utf-8", words);
        code = 400;
        words = NOTHING;
        return true;
    }

private:
    static constexpr const char *NOTHING = "Not printed. No file came with that.";
    bool open = false;
    int code = 400;
    const char *words = NOTHING;
};

static void send_page()
{
    server.sendHeader("Content-Security-Policy",
                      "default-src 'self' 'unsafe-inline'; frame-ancestors 'none'");
    server.send(200, "text/html; charset=utf-8", page_html);
}

static void send_status()
{
    const char *words;

    {
        Hold hold;
        words = emboss_station_words(&station);
    }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain; charset=utf-8", words);
}

static void close_raw(bool arrived)
{
    if (raw_file) {
        int code;

        raw.print(file_close(arrived, &code));
        raw.print("\r\n");
        raw_file = false;
    }
    raw.stop();
}

/* Plain bytes on port 9100. The file ends when the sender closes the connection. */
static void run_raw()
{
    uint8_t data[512];
    int n;

    if (!raw) {
        raw = raw_server.available();
        raw_at = millis();
        return;
    }
    if (raw.available() > 0) {
        if (!raw_file && !file_open()) {
            raw_at = millis();
            return; /* the sender waits for the job before it */
        }
        raw_file = true;
        raw_at = millis();
        n = raw.read(data, sizeof data);
        if (n > 0 && !file_data(data, (size_t)n)) {
            close_raw(true);
        }
        return;
    }
    if (!raw.connected()) {
        close_raw(true);
    } else if (millis() - raw_at > RAW_SILENCE_MS) {
        close_raw(false);
    }
}

__attribute__((unused)) static void run_wifi()
{
    static const char *headers[] = {"X-Braillatron", "Content-Length"};
    static bool serving;
    static bool connected;
    bool is = WiFi.status() == WL_CONNECTED;

    if (is != connected) {
        connected = is;
        {
            Hold hold;
            strlcpy(shared_address, is ? WiFi.localIP().toString().c_str() : "",
                    sizeof shared_address);
        }
        if (is) {
            MDNS.end();
            if (MDNS.begin(HOST_NAME)) {
                MDNS.addService("http", "tcp", 80);
            }
        }
        if (is && !serving) {
            serving = true;
            server.on("/", HTTP_GET, send_page);
            server.on("/status", HTTP_GET, send_status);
            server.addHandler(new PrintHandler());
            server.collectHeaders(headers, sizeof headers / sizeof headers[0]);
            server.begin();
            raw_server.begin();
        }
    }
    if (serving) {
        server.handleClient();
        run_raw();
    }
}

/* ------------------------------------------------------------------- main */

void setup()
{
    static const emboss_flash flash_calls = {NULL, EMBOSS_FILE_MAX, flash_read, flash_write,
                                             flash_erase};
    static const emboss_inbox_calls calls = {NULL, inbox_open, inbox_data, inbox_close, setting};
    static const emboss_station_hal hal = {NULL,       now_ms,     read_button, signal_on,
                                           link_read,  link_write, file_read,   network};
    uart_config_t link = {};

    pinMode(PIN_BEEPER, OUTPUT);
    pinMode(PIN_PULSE_PAD, OUTPUT);
    signal_on(NULL, 0);
    pinMode(PIN_PAPER, INPUT_PULLUP);
    pinMode(PIN_GO, INPUT_PULLUP);
    pinMode(PIN_INFO, INPUT_PULLUP);
    delay(10); /* for the pull-ups */

    link.baud_rate = 115200;
    link.data_bits = UART_DATA_8_BITS;
    link.parity = UART_PARITY_DISABLE;
    link.stop_bits = UART_STOP_BITS_1;
    link.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    link.source_clk = UART_SCLK_APB;
    /* Room for two whole pages, so that sending one never holds up the heartbeat. */
    ESP_ERROR_CHECK(uart_driver_install(LINK, 1024, 16384, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(LINK, &link));
    ESP_ERROR_CHECK(uart_set_pin(LINK, PIN_LINK_TX, PIN_LINK_RX, UART_PIN_NO_CHANGE,
                                 UART_PIN_NO_CHANGE));
    gpio_pullup_en((gpio_num_t)PIN_LINK_RX);

    lock = xSemaphoreCreateMutex();
    partition = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, (esp_partition_subtype_t)0x40,
                                         "spool");
    if (lock == NULL || partition == NULL) {
        ESP_ERROR_CHECK(ESP_ERR_NOT_FOUND); /* restarts; the Spider stays stopped */
    }
    emboss_spool_init(&spool, &flash_calls);
    emboss_inbox_init(&inbox, &calls);
    emboss_station_init(&station, &hal);

    /* If the station ever hangs, restart. The Spider stops a second after the last heartbeat. */
    ESP_ERROR_CHECK(esp_task_wdt_init(3, true));
    disableCore0WDT(); /* only the station matters; Wi-Fi may keep the other core busy */
    if (xTaskCreatePinnedToCore(station_task, "station", 6144, NULL, 10, NULL, 1) != pdPASS) {
        ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    }
    usb_begin();
    join();
}

void loop()
{
    run_usb();
    run_brfstat();
#ifndef EMBOSS_EMULATOR
    run_wifi();
#endif
    if (station_free()) {
        (void)emboss_spool_wipe(&spool); /* one piece each time round */
    }
    delay(1);
}
