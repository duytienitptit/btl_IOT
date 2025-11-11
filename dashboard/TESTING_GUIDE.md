# 🧪 Testing Guide - IoT Dashboard System

Tài liệu hướng dẫn kiểm tra và xác thực hệ thống Dashboard cho dự án phân loại trái cây.

---

## 📋 CHECKLIST TỔNG QUAN

### ✅ Giai đoạn 1: Chuẩn bị
- [ ] Tất cả phần cứng đã kết nối đúng theo `SO_DO_KET_NOI.md`
- [ ] Đã cài đặt đầy đủ thư viện Arduino
- [ ] Đã giải nén và cài Edge Impulse library
- [ ] Có kết nối WiFi ổn định
- [ ] Có web browser hiện đại

### ✅ Giai đoạn 2: Upload & Khởi động
- [ ] Master code upload thành công
- [ ] Slave code upload thành công
- [ ] Master hiển thị IP address trên Serial Monitor
- [ ] Slave hiển thị "READY" trên Serial
- [ ] Dashboard mở được trong browser

### ✅ Giai đoạn 3: Kết nối
- [ ] Dashboard kết nối thành công với ESP32
- [ ] Connection indicator chuyển sang màu xanh
- [ ] Status panel hiển thị dữ liệu real-time
- [ ] Logs panel nhận được messages

### ✅ Giai đoạn 4: Chức năng
- [ ] Tất cả API endpoints hoạt động
- [ ] Manual controls hoạt động
- [ ] Image capture hoạt động
- [ ] Statistics cập nhật đúng
- [ ] History table hiển thị đúng

---

## 🔧 UNIT TESTS

### Test 1: WiFi Connection (ESP32 Master)

**Mục đích:** Xác nhận ESP32 kết nối WiFi và khởi động HTTP server

**Các bước:**
1. Upload `master.ino` lên ESP32
2. Mở Serial Monitor (115200 baud)
3. Nhấn nút Reset trên ESP32

**Kết quả mong đợi:**
```
[MASTER] Connecting to WiFi..... Connected!
[MASTER] IP Address: 192.168.x.x
[MASTER] HTTP Server started
[MASTER] System initialized and ready
[MASTER] READY
```

**Pass/Fail:** ______

---

### Test 2: ESP32-CAM Initialization (Slave)

**Mục đích:** Xác nhận camera và AI model khởi tạo thành công

**Các bước:**
1. Upload `slave.ino` lên ESP32-CAM
2. Kết nối UART với Master
3. Quan sát Serial của Master

**Kết quả mong đợi:**
```
[CAM] Camera initialized
[CAM] READY
```

**Pass/Fail:** ______

---

### Test 3: HTTP API - /status Endpoint

**Mục đích:** Kiểm tra endpoint trả về status JSON hợp lệ

**Các bước:**
1. Lấy IP của ESP32 từ Serial Monitor
2. Mở browser/Postman
3. Truy cập: `http://<ESP32_IP>/status`

**Kết quả mong đợi:**
```json
{
  "lux": 45.3,
  "flash": false,
  "objectPresent": false,
  "cupPosition": "ONION",
  "stepperPos": 0,
  "waitingResult": false
}
```

**Verify:**
- [ ] Status code: 200 OK
- [ ] Content-Type: application/json
- [ ] JSON format hợp lệ
- [ ] Các field có giá trị đúng kiểu

**Pass/Fail:** ______

---

### Test 4: HTTP API - /logs Endpoint

**Mục đích:** Kiểm tra logs được trả về đúng format

**Các bước:**
1. Truy cập: `http://<ESP32_IP>/logs`
2. Gửi vài lệnh qua Serial để tạo logs
3. Refresh endpoint

**Kết quả mong đợi:**
```json
{
  "logs": [
    "[MASTER] Some log message",
    "[CAM] Another message"
  ]
}
```

**Verify:**
- [ ] Logs array có dữ liệu
- [ ] Logs mới xuất hiện sau mỗi lần refresh

**Pass/Fail:** ______

---

### Test 5: HTTP API - /stats Endpoint

**Mục đích:** Kiểm tra statistics tracking

**Các bước:**
1. Truy cập: `http://<ESP32_IP>/stats`
2. Chạy vài lần phân loại
3. Refresh endpoint

**Kết quả mong đợi:**
```json
{
  "garlicCount": 2,
  "onionCount": 1,
  "lastLabel": "garlic",
  "lastConfidence": 0.9234,
  "history": [...]
}
```

**Verify:**
- [ ] Counters tăng đúng
- [ ] History có records mới
- [ ] lastLabel và lastConfidence cập nhật

**Pass/Fail:** ______

---

### Test 6: HTTP API - /command Endpoint

**Mục đích:** Kiểm tra remote control commands

**Các bước:**
1. Dùng Postman/curl gửi POST request:
   ```bash
   curl -X POST http://<ESP32_IP>/command \
   -H "Content-Type: application/json" \
   -d '{"action":"flash_on","params":{}}'
   ```
2. Quan sát LED flash trên ESP32-CAM
3. Kiểm tra logs

**Commands để test:**
- [ ] `flash_on` - LED bật
- [ ] `flash_off` - LED tắt
- [ ] `test_servo` - Servo chuyển động
- [ ] `move_cup_garlic` - Stepper quay
- [ ] `move_cup_onion` - Stepper quay ngược
- [ ] `trigger_run` - Chạy inference

**Kết quả mong đợi:**
```json
{
  "status": "OK"
}
```

**Pass/Fail:** ______

---

### Test 7: HTTP API - /image Endpoint

**Mục đích:** Kiểm tra image transfer

**Các bước:**
1. Gửi lệnh `GET_IMAGE` qua Serial
2. Đợi ESP32-CAM capture và gửi
3. Truy cập: `http://<ESP32_IP>/image`

**Kết quả mong đợi:**
- Browser hiển thị ảnh JPEG
- Logs có: `[MASTER] Image received (XXXX bytes)`

**Verify:**
- [ ] Ảnh hiển thị đúng
- [ ] Kích thước hợp lý (< 100KB)
- [ ] Content-Type: image/jpeg

**Pass/Fail:** ______

---

## 🖥️ INTEGRATION TESTS

### Test 8: Dashboard Connectivity

**Mục đích:** Kiểm tra dashboard kết nối với ESP32

**Các bước:**
1. Mở `dashboard/index.html` trong browser
2. Click Settings, nhập IP của ESP32
3. Click "Save & Connect"
4. Đợi 5 giây

**Kết quả mong đợi:**
- [ ] Connection indicator chuyển xanh
- [ ] Status panel hiển thị dữ liệu
- [ ] Logs panel có messages
- [ ] Không có lỗi trong Console (F12)

**Pass/Fail:** ______

---

### Test 9: Real-time Status Updates

**Mục đích:** Verify dashboard cập nhật real-time

**Các bước:**
1. Dashboard đã connected
2. Che cảm biến BH1750 bằng tay (giảm ánh sáng)
3. Quan sát dashboard

**Kết quả mong đợi:**
- [ ] Lux value giảm trong 1-2 giây
- [ ] Flash status chuyển sang "ON"
- [ ] Logs hiển thị: "Lux low, requesting flash ON"

**Pass/Fail:** ______

---

### Test 10: Manual Control - Flash

**Mục đích:** Test điều khiển flash từ dashboard

**Các bước:**
1. Click nút "Flash ON" trên dashboard
2. Quan sát LED trên ESP32-CAM
3. Click nút "Flash OFF"

**Kết quả mong đợi:**
- [ ] LED bật khi click ON
- [ ] LED tắt khi click OFF
- [ ] Logs hiển thị "[WEB] Command received: flash_on/off"

**Pass/Fail:** ______

---

### Test 11: Manual Control - Servo

**Mục đích:** Test điều khiển servo

**Các bước:**
1. Click nút "Test Servo Push"
2. Quan sát servo motor
3. Thử slider "Servo Angle" và click "Set Servo Angle"

**Kết quả mong đợi:**
- [ ] Servo quay từ 120° → 0° → 120°
- [ ] Slider control hoạt động
- [ ] Logs hiển thị "[WEB] Servo set to X degrees"

**Pass/Fail:** ______

---

### Test 12: Manual Control - Stepper

**Mục đích:** Test điều khiển stepper motor

**Các bước:**
1. Quan sát vị trí hiện tại của cốc
2. Click "Move Cup to Garlic"
3. Đợi stepper quay xong
4. Click "Move Cup to Onion"

**Kết quả mong đợi:**
- [ ] Stepper quay 180° (2048 steps)
- [ ] Cup Position cập nhật đúng
- [ ] Stepper Pos thay đổi
- [ ] Logs: "[MASTER] Rotating stepper XXX steps"

**Pass/Fail:** ______

---

### Test 13: Image Capture

**Mục đích:** Test chụp ảnh và hiển thị

**Các bước:**
1. Click nút "Capture Test Image"
2. Đợi 2-3 giây
3. Quan sát Image Viewer panel

**Kết quả mong đợi:**
- [ ] Ảnh hiển thị trong Image Viewer
- [ ] Logs: "[SLAVE] Image sent (XXXX bytes)"
- [ ] Logs: "[MASTER] Image received (XXXX bytes)"

**Pass/Fail:** ______

---

### Test 14: Trigger Classification (Manual)

**Mục đích:** Test phân loại thủ công

**Các bước:**
1. Đặt quả hành/tỏi vào vị trí
2. Click "Trigger Classification"
3. Đợi ~5-10 giây
4. Quan sát kết quả

**Kết quả mong đợi:**
- [ ] Processing Status = "YES" trong khi chạy
- [ ] Logs: "[SLAVE] RUN START"
- [ ] Logs: "Final majority over 5 runs: garlic/onion"
- [ ] Image hiển thị với label và confidence
- [ ] Statistics chart cập nhật
- [ ] History table có record mới
- [ ] Stepper quay đến đúng vị trí
- [ ] Servo đẩy quả

**Pass/Fail:** ______

---

### Test 15: Automatic Classification

**Mục đích:** Test phân loại tự động

**Các bước:**
1. Dashboard đã kết nối
2. Đặt quả vào vị trí cảm biến LM393
3. Không click gì, chờ hệ thống tự động
4. Quan sát toàn bộ quy trình

**Kết quả mong đợi:**
- [ ] Object Status = "YES"
- [ ] Tự động trigger RUN
- [ ] Inference chạy (5 lần)
- [ ] Kết quả hiển thị
- [ ] Cốc tự động quay
- [ ] Servo tự động đẩy
- [ ] Cooldown 2 giây trước lần tiếp

**Pass/Fail:** ______

---

### Test 16: Statistics Tracking

**Mục đích:** Verify thống kê đếm đúng

**Các bước:**
1. Reset ESP32 (stats về 0)
2. Chạy 3 lần phân loại Garlic
3. Chạy 2 lần phân loại Onion
4. Quan sát dashboard

**Kết quả mong đợi:**
- [ ] Garlic Count = 3
- [ ] Onion Count = 2
- [ ] Pie chart hiển thị tỉ lệ đúng
- [ ] History table có 5 records
- [ ] Timestamps đúng

**Pass/Fail:** ______

---

### Test 17: Log Viewer

**Mục đích:** Test hiển thị và quản lý logs

**Các bước:**
1. Chạy nhiều actions để tạo logs
2. Quan sát Log Viewer auto-scroll
3. Click nút "Clear"

**Kết quả mong đợi:**
- [ ] Logs auto-scroll to bottom
- [ ] Color coding đúng (Master: xanh, CAM: cam, STATUS: xanh dương)
- [ ] Logs clear khi click Clear
- [ ] Max 100 logs (cũ nhất bị xóa)

**Pass/Fail:** ______

---

### Test 18: Connection Loss Handling

**Mục đích:** Test xử lý khi mất kết nối

**Các bước:**
1. Dashboard connected
2. Ngắt nguồn ESP32 (hoặc disconnect WiFi)
3. Đợi 5 giây
4. Bật lại ESP32

**Kết quả mong đợi:**
- [ ] Connection indicator chuyển đỏ
- [ ] Status displays không cập nhật
- [ ] Không có lỗi JavaScript
- [ ] Tự động reconnect khi ESP32 online

**Pass/Fail:** ______

---

### Test 19: Concurrent Operations

**Mục đích:** Test nhiều thao tác cùng lúc

**Các bước:**
1. Trong lúc inference đang chạy (waitingResult = true)
2. Thử click các nút khác (Flash, Servo, Move Cup)

**Kết quả mong đợi:**
- [ ] Các lệnh khác vẫn hoạt động
- [ ] Inference không bị gián đoạn
- [ ] Không có deadlock hoặc crash

**Pass/Fail:** ______

---

### Test 20: Long-term Stability

**Mục đích:** Test ổn định trong thời gian dài

**Các bước:**
1. Để dashboard mở trong 30 phút
2. Chạy 10+ lần phân loại
3. Kiểm tra memory leaks

**Kết quả mong đợi:**
- [ ] Dashboard vẫn responsive
- [ ] Không có memory leak (check Task Manager)
- [ ] ESP32 không bị crash/restart
- [ ] All features vẫn hoạt động

**Pass/Fail:** ______

---

## 📊 PERFORMANCE TESTS

### Test P1: API Response Time

**Benchmark:**
- `/status` endpoint < 50ms
- `/logs` endpoint < 100ms
- `/stats` endpoint < 100ms
- `/command` POST < 200ms
- `/image` endpoint < 2000ms

**Cách đo:**
1. Dùng browser DevTools → Network tab
2. Refresh endpoints nhiều lần
3. Tính average response time

**Kết quả:**
- /status: ______ ms
- /logs: ______ ms
- /stats: ______ ms
- /command: ______ ms
- /image: ______ ms

**Pass/Fail:** ______

---

### Test P2: Image Transfer Speed

**Benchmark:** Image transfer < 3 seconds

**Các bước:**
1. Gửi GET_IMAGE command
2. Đo thời gian từ lúc gửi đến khi Master nhận xong

**Kết quả:**
- Image size: ______ KB
- Transfer time: ______ seconds
- Speed: ______ KB/s

**Pass/Fail:** ______

---

### Test P3: Inference Time

**Benchmark:** 5 inferences < 15 seconds

**Các bước:**
1. Note timestamp khi gửi RUN
2. Note timestamp khi nhận RUN END
3. Tính delta

**Kết quả:**
- Total time: ______ seconds
- Average per inference: ______ seconds

**Pass/Fail:** ______

---

## 🐛 ERROR HANDLING TESTS

### Test E1: Invalid IP Address

**Các bước:**
1. Nhập IP sai: "999.999.999.999"
2. Click Save & Connect

**Kết quả mong đợi:**
- [ ] Connection fails gracefully
- [ ] Error message in logs
- [ ] UI không bị crash

**Pass/Fail:** ______

---

### Test E2: ESP32 Offline

**Các bước:**
1. Disconnect ESP32 khỏi WiFi
2. Dashboard tiếp tục polling

**Kết quả mong đợi:**
- [ ] Connection indicator = red
- [ ] Console có fetch errors (ok, expected)
- [ ] Dashboard không crash

**Pass/Fail:** ______

---

### Test E3: Invalid Command

**Các bước:**
1. POST invalid action: `{"action":"invalid_cmd"}`

**Kết quả mong đợi:**
- [ ] Response: `{"status":"ERROR"}`
- [ ] Logs: không có crash
- [ ] ESP32 vẫn hoạt động bình thường

**Pass/Fail:** ______

---

### Test E4: Rapid Clicks

**Các bước:**
1. Click nhanh "Trigger Classification" 5 lần liên tục

**Kết quả mong đợi:**
- [ ] Chỉ 1 inference chạy (có cooldown)
- [ ] Hoặc queue các lệnh
- [ ] Không bị crash

**Pass/Fail:** ______

---

## 📝 TEST SUMMARY

### Overall Results

| Category | Tests Passed | Tests Failed | Pass Rate |
|----------|--------------|--------------|-----------|
| Unit Tests | __ / 7 | __ / 7 | __% |
| Integration Tests | __ / 13 | __ / 13 | __% |
| Performance Tests | __ / 3 | __ / 3 | __% |
| Error Handling | __ / 4 | __ / 4 | __% |
| **TOTAL** | **__ / 27** | **__ / 27** | **__%** |

### Known Issues

1. _______________________________________________
2. _______________________________________________
3. _______________________________________________

### Recommended Fixes

1. _______________________________________________
2. _______________________________________________
3. _______________________________________________

---

## ✅ FINAL CHECKLIST

Trước khi demo, đảm bảo:

- [ ] Tất cả tests pass ≥ 90%
- [ ] Dashboard kết nối stable
- [ ] Image capture hoạt động
- [ ] Auto classification hoạt động
- [ ] Manual controls hoạt động
- [ ] Statistics tracking đúng
- [ ] Logs hiển thị rõ ràng
- [ ] Performance đáp ứng yêu cầu
- [ ] Đã test với nhiều mẫu (garlic/onion)
- [ ] Phần cứng kết nối chắc chắn
- [ ] Có plan B nếu WiFi fail

---

## 📞 EMERGENCY PROCEDURES

### Nếu ESP32 crash trong demo:
1. Nhấn nút Reset
2. Đợi reconnect (~10s)
3. Continue demo

### Nếu WiFi fail:
1. Switch sang Mobile Hotspot
2. Update IP trong Settings
3. Reconnect

### Nếu Dashboard hang:
1. Refresh page (F5)
2. Re-enter IP
3. Continue

### Nếu Camera fail:
1. Demo manual controls (servo/stepper)
2. Explain AI model trong lúc debug
3. Restart ESP32-CAM

---

**Testing Date:** _______________  
**Tester Name:** _______________  
**Hardware Version:** _______________  
**Software Version:** _______________  

**Notes:**
_________________________________________________________________
_________________________________________________________________
_________________________________________________________________

