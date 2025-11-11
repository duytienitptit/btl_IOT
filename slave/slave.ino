#include <alecducthien-project-1_inferencing.h>
#include "edge-impulse-sdk/dsp/image/image.hpp"

#include "esp_camera.h"

#include <stdarg.h>
#include <stdio.h>
#include <cstring>

// Camera pin definitions for AI-Thinker module
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define FLASH_GPIO_NUM     4

#define CAM_RX_PIN        15
#define CAM_TX_PIN        14

HardwareSerial CamSerial(2);

/* Constant defines -------------------------------------------------------- */
#define EI_CAMERA_RAW_FRAME_BUFFER_COLS           320
#define EI_CAMERA_RAW_FRAME_BUFFER_ROWS           240
#define EI_CAMERA_FRAME_BYTE_SIZE                 3

/* Private variables ------------------------------------------------------- */
static bool debug_nn = false; // Set this to true to see e.g. features generated from the raw signal
static bool is_initialised = false;
uint8_t *snapshot_buf = nullptr; //points to the output of the capture

static camera_config_t camera_config = {
    .pin_pwdn = PWDN_GPIO_NUM,
    .pin_reset = RESET_GPIO_NUM,
    .pin_xclk = XCLK_GPIO_NUM,
    .pin_sscb_sda = SIOD_GPIO_NUM,
    .pin_sscb_scl = SIOC_GPIO_NUM,

    .pin_d7 = Y9_GPIO_NUM,
    .pin_d6 = Y8_GPIO_NUM,
    .pin_d5 = Y7_GPIO_NUM,
    .pin_d4 = Y6_GPIO_NUM,
    .pin_d3 = Y5_GPIO_NUM,
    .pin_d2 = Y4_GPIO_NUM,
    .pin_d1 = Y3_GPIO_NUM,
    .pin_d0 = Y2_GPIO_NUM,
    .pin_vsync = VSYNC_GPIO_NUM,
    .pin_href = HREF_GPIO_NUM,
    .pin_pclk = PCLK_GPIO_NUM,

    //XCLK 20MHz or 10MHz for OV2640 double FPS (Experimental)
    .xclk_freq_hz = 20000000,
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_JPEG, //YUV422,GRAYSCALE,RGB565,JPEG
    .frame_size = FRAMESIZE_QVGA,    //QQVGA-UXGA Do not use sizes above QVGA when not JPEG

    .jpeg_quality = 12, //0-63 lower number means higher quality
    .fb_count = 1,       //if more than one, i2s runs in continuous mode. Use only with JPEG
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
};

extern void ei_printf(const char *format, ...)
{
    char buffer[256];
    va_list args;
    va_start(args, format);
    int len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    if (len > 0) {
        // Truncate if message larger than buffer
        if (len >= (int)sizeof(buffer)) {
            len = sizeof(buffer) - 1;
        }
        CamSerial.write((const uint8_t*)buffer, len);
    }
}

/* Function definitions ------------------------------------------------------- */
bool ei_camera_init(void);
void ei_camera_deinit(void);
bool ei_camera_capture(uint32_t img_width, uint32_t img_height, uint8_t *out_buf) ;
void run_five_inferences_and_report_best();

/**
* @brief      Arduino setup function
*/
void setup()
{
    // put your setup code here, to run once:
    Serial.begin(115200); // optional local debug
    CamSerial.begin(115200, SERIAL_8N1, CAM_RX_PIN, CAM_TX_PIN);

    pinMode(FLASH_GPIO_NUM, OUTPUT);
    digitalWrite(FLASH_GPIO_NUM, LOW);

    if (ei_camera_init() == false) {
        ei_printf("[SLAVE] Failed to initialize Camera!\r\n");
    }
    else {
        ei_printf("[SLAVE] Camera initialized\r\n");
    }

    ei_printf("[SLAVE] READY\r\n");
}

/**
* @brief      Get data and run inferencing
*
* @param[in]  debug  Get debug info if true
*/
// Global variable to store last captured image
camera_fb_t *last_fb = nullptr;

void loop()
{
    if (CamSerial.available() > 0) {
        String cmd = CamSerial.readStringUntil('\n');
        cmd.trim();
        cmd.toUpperCase();

        if (cmd == "FLASH_ON") {
            digitalWrite(FLASH_GPIO_NUM, HIGH);
            ei_printf("[SLAVE] FLASH ON\r\n");
        }
        else if (cmd == "FLASH_OFF") {
            digitalWrite(FLASH_GPIO_NUM, LOW);
            ei_printf("[SLAVE] FLASH OFF\r\n");
        }
        else if (cmd == "RUN") {
            ei_printf("[SLAVE] RUN START\r\n");
            run_five_inferences_and_report_best();
            ei_printf("[SLAVE] RUN END\r\n");
        }
        else if (cmd == "GET_IMAGE") {
            ei_printf("[SLAVE] GET_IMAGE command received\r\n");
            send_image_to_master();
        }
        else if (cmd.length() > 0) {
            ei_printf("[SLAVE] UNKNOWN COMMAND: %s\r\n", cmd.c_str());
        }
    }
    else {
        ei_sleep(10);
    }
}

/**
 * @brief   Setup image sensor & start streaming
 *
 * @retval  false if initialisation failed
 */
bool ei_camera_init(void) {

    if (is_initialised) return true;

    //initialize the camera
    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
      ei_printf("Camera init failed with error 0x%x\r\n", err);
      return false;
    }

    sensor_t * s = esp_camera_sensor_get();
    // initial sensors are flipped vertically and colors are a bit saturated
    if (s->id.PID == OV3660_PID) {
      s->set_vflip(s, 1); // flip it back
      s->set_brightness(s, 1); // up the brightness just a bit
      s->set_saturation(s, 0); // lower the saturation
    }

    is_initialised = true;
    return true;
}

/**
 * @brief      Stop streaming of sensor data
 */
void ei_camera_deinit(void) {

    //deinitialize the camera
    esp_err_t err = esp_camera_deinit();

    if (err != ESP_OK)
    {
        ei_printf("Camera deinit failed\n");
        return;
    }

    is_initialised = false;
    return;
}


/**
 * @brief      Capture, rescale and crop image
 *
 * @param[in]  img_width     width of output image
 * @param[in]  img_height    height of output image
 * @param[in]  out_buf       pointer to store output image, NULL may be used
 *                           if ei_camera_frame_buffer is to be used for capture and resize/cropping.
 *
 * @retval     false if not initialised, image captured, rescaled or cropped failed
 *
 */
bool ei_camera_capture(uint32_t img_width, uint32_t img_height, uint8_t *out_buf) {
    bool do_resize = false;

    if (!is_initialised) {
        ei_printf("ERR: Camera is not initialized\r\n");
        return false;
    }

    camera_fb_t *fb = esp_camera_fb_get();

    if (!fb) {
        ei_printf("Camera capture failed\n");
        return false;
    }

   bool converted = fmt2rgb888(fb->buf, fb->len, PIXFORMAT_JPEG, snapshot_buf);

   esp_camera_fb_return(fb);

   if(!converted){
       ei_printf("Conversion failed\n");
       return false;
   }

    if ((img_width != EI_CAMERA_RAW_FRAME_BUFFER_COLS)
        || (img_height != EI_CAMERA_RAW_FRAME_BUFFER_ROWS)) {
        do_resize = true;
    }

    if (do_resize) {
        ei::image::processing::crop_and_interpolate_rgb888(
        snapshot_buf,
        EI_CAMERA_RAW_FRAME_BUFFER_COLS,
        EI_CAMERA_RAW_FRAME_BUFFER_ROWS,
        out_buf,
        img_width,
        img_height);
    }


    return true;
}

/**
 * @brief Run 5 inferences and report the single highest-confidence class across all 5
 */
void run_five_inferences_and_report_best() {
#if EI_CLASSIFIER_OBJECT_DETECTION == 1
    struct LabelStat {
        const char* label;
        int count;
        float sumScore;
    };
    LabelStat stats[32];
    int statsCount = 0;
#else
    int counts[EI_CLASSIFIER_LABEL_COUNT] = {0};
    float sumScores[EI_CLASSIFIER_LABEL_COUNT] = {0};
    float maxScores[EI_CLASSIFIER_LABEL_COUNT] = {0};
#endif

    for (int i = 0; i < 5; i++) {
        if (ei_sleep(5) != EI_IMPULSE_OK) {
            return;
        }

        snapshot_buf = (uint8_t*)malloc(EI_CAMERA_RAW_FRAME_BUFFER_COLS * EI_CAMERA_RAW_FRAME_BUFFER_ROWS * EI_CAMERA_FRAME_BYTE_SIZE);
        if(snapshot_buf == nullptr) {
            ei_printf("ERR: Failed to allocate snapshot buffer!\n");
            return;
        }

        ei::signal_t signal;
        signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
        signal.get_data = &ei_camera_get_data;

        // capture into snapshot_buf, and resize into a temporary buffer if needed
        uint8_t* resized_buf = snapshot_buf; // destination pointer used by ei_camera_capture
        if (ei_camera_capture((size_t)EI_CLASSIFIER_INPUT_WIDTH, (size_t)EI_CLASSIFIER_INPUT_HEIGHT, resized_buf) == false) {
            ei_printf("Failed to capture image\r\n");
            free(snapshot_buf);
            return;
        }

        ei_impulse_result_t result = { 0 };
        EI_IMPULSE_ERROR err = run_classifier(&signal, &result, debug_nn);
        if (err != EI_IMPULSE_OK) {
            ei_printf("ERR: Failed to run classifier (%d)\n", err);
            free(snapshot_buf);
            snapshot_buf = nullptr;
            return;
        }

#if EI_CLASSIFIER_OBJECT_DETECTION == 1
        // For OD model: pick the single highest-confidence bounding box (if any)
        float best_iter_value = -1.0f;
        const char* best_iter_label = nullptr;
        for (uint32_t j = 0; j < result.bounding_boxes_count; j++) {
            ei_impulse_result_bounding_box_t bb = result.bounding_boxes[j];
            if (bb.value > best_iter_value) {
                best_iter_value = bb.value;
                best_iter_label = bb.label;
            }
        }
        if (best_iter_label != nullptr) {
            int found = -1;
            for (int k = 0; k < statsCount; k++) {
                if (strcmp(stats[k].label, best_iter_label) == 0) {
                    found = k;
                    break;
                }
            }
            if (found == -1 && statsCount < (int)(sizeof(stats)/sizeof(stats[0]))) {
                stats[statsCount] = { best_iter_label, 1, best_iter_value };
                statsCount++;
            } else if (found != -1) {
                stats[found].count += 1;
                stats[found].sumScore += best_iter_value;
            }
        }
#else
        // Classification model: pick highest-confidence class this iteration
        float best_iter_value = -1.0f;
        const char* best_iter_label = nullptr;
        for (uint16_t j = 0; j < EI_CLASSIFIER_LABEL_COUNT; j++) {
            float v = result.classification[j].value;
            if (v > best_iter_value) {
                best_iter_value = v;
                best_iter_label = ei_classifier_inferencing_categories[j];
            }
        }
        if (best_iter_label != nullptr) {
            for (uint16_t j = 0; j < EI_CLASSIFIER_LABEL_COUNT; j++) {
                if (strcmp(best_iter_label, ei_classifier_inferencing_categories[j]) == 0) {
                    counts[j] += 1;
                    sumScores[j] += best_iter_value;
                    if (best_iter_value > maxScores[j]) {
                        maxScores[j] = best_iter_value;
                    }
                    break;
                }
            }
        }
#endif

#if EI_CLASSIFIER_HAS_ANOMALY
        // Optional: show per-iteration anomaly briefly
        ei_printf("Iter %d anomaly: %.3f\n", i + 1, result.anomaly);
#endif

        free(snapshot_buf);
        snapshot_buf = nullptr;
    }

#if EI_CLASSIFIER_OBJECT_DETECTION == 1
    if (statsCount > 0) {
        int bestIdx = 0;
        for (int i = 1; i < statsCount; i++) {
            if (stats[i].count > stats[bestIdx].count) {
                bestIdx = i;
            } else if (stats[i].count == stats[bestIdx].count && stats[i].sumScore > stats[bestIdx].sumScore) {
                bestIdx = i;
            }
        }
        float avgScore = stats[bestIdx].sumScore / (float)stats[bestIdx].count;
        ei_printf("Final majority over 5 runs: %s (count=%d, avg=%.5f)\r\n",
            stats[bestIdx].label, stats[bestIdx].count, avgScore);
    } else {
        ei_printf("No valid prediction obtained.\r\n");
    }
#else
    int winningIndex = -1;
    for (uint16_t j = 0; j < EI_CLASSIFIER_LABEL_COUNT; j++) {
        if (counts[j] == 0) {
            continue;
        }
        if (winningIndex == -1 ||
            counts[j] > counts[winningIndex] ||
            (counts[j] == counts[winningIndex] && sumScores[j] > sumScores[winningIndex])) {
            winningIndex = j;
        }
    }

    if (winningIndex >= 0) {
        float avgScore = sumScores[winningIndex] / (float)counts[winningIndex];
        ei_printf("Final majority over 5 runs: %s (count=%d, avg=%.5f, max=%.5f)\r\n",
            ei_classifier_inferencing_categories[winningIndex],
            counts[winningIndex],
            avgScore,
            maxScores[winningIndex]);
    } else {
        ei_printf("No valid prediction obtained.\r\n");
    }
#endif
    ei_printf("Waiting for next 'run'...\r\n");
}

static int ei_camera_get_data(size_t offset, size_t length, float *out_ptr)
{
    // we already have a RGB888 buffer, so recalculate offset into pixel index
    size_t pixel_ix = offset * 3;
    size_t pixels_left = length;
    size_t out_ptr_ix = 0;

    while (pixels_left != 0) {
        // Swap BGR to RGB here
        // due to https://github.com/espressif/esp32-camera/issues/379
        out_ptr[out_ptr_ix] = (snapshot_buf[pixel_ix + 2] << 16) + (snapshot_buf[pixel_ix + 1] << 8) + snapshot_buf[pixel_ix];

        // go to the next pixel
        out_ptr_ix++;
        pixel_ix+=3;
        pixels_left--;
    }
    // and done!
    return 0;
}

/**
 * @brief Capture a fresh image and send it to Master via UART
 */
void send_image_to_master() {
    // Capture a new frame
    camera_fb_t *fb = esp_camera_fb_get();
    
    if (!fb) {
        ei_printf("[SLAVE] Failed to capture image for transfer\r\n");
        return;
    }
    
    // Send image size header
    ei_printf("IMAGE_START:%d\r\n", fb->len);
    
    // Send image data in chunks
    const size_t CHUNK_SIZE = 1024;
    for (size_t i = 0; i < fb->len; i += CHUNK_SIZE) {
        size_t chunk_len = (i + CHUNK_SIZE > fb->len) ? (fb->len - i) : CHUNK_SIZE;
        CamSerial.write(&fb->buf[i], chunk_len);
        ei_sleep(5); // Small delay to avoid buffer overflow
    }
    
    ei_printf("IMAGE_END\r\n");
    ei_printf("[SLAVE] Image sent (%d bytes)\r\n", fb->len);
    
    // Release frame buffer
    esp_camera_fb_return(fb);
}

/**
 * @brief Capture and store image for later retrieval
 */
void capture_and_store_image() {
    // Free previous image if exists
    if (last_fb) {
        esp_camera_fb_return(last_fb);
        last_fb = nullptr;
    }
    
    // Capture new frame
    last_fb = esp_camera_fb_get();
    
    if (last_fb) {
        ei_printf("[SLAVE] Image captured and stored (%d bytes)\r\n", last_fb->len);
    } else {
        ei_printf("[SLAVE] Failed to capture and store image\r\n");
    }
}

#if !defined(EI_CLASSIFIER_SENSOR) || EI_CLASSIFIER_SENSOR != EI_CLASSIFIER_SENSOR_CAMERA
#error "Invalid model for current sensor"
#endif
