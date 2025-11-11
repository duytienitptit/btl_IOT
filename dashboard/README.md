# 🎯 IoT Fruit Classification Dashboard

Dashboard web để giám sát và điều khiển hệ thống phân loại trái cây (Garlic/Onion) sử dụng ESP32 Master + ESP32-CAM Slave.

![Dashboard Preview](https://img.shields.io/badge/Status-Ready-green)

---

## 📋 MỤC LỤC

- [Tính năng](#-tính-năng)
- [Yêu cầu hệ thống](#-yêu-cầu-hệ-thống)
- [Cài đặt](#-cài-đặt)
- [Sử dụng](#-sử-dụng)
- [API Endpoints](#-api-endpoints)
- [Xử lý sự cố](#-xử-lý-sự-cố)

---

## ✨ TÍNH NĂNG

### 1. **Giám sát Real-time**
- 📊 Hiển thị độ sáng (Lux) từ cảm biến BH1750
- 💡 Trạng thái đèn Flash (ON/OFF)
- 🎯 Phát hiện vật thể (Object Sensor)
- 🥤 Vị trí cốc hiện tại (GARLIC/ONION)
- ⚙️ Vị trí Stepper Motor
- 🔄 Trạng thái xử lý AI

### 2. **Hiển thị Kết quả Phân loại**
- 📷 Ảnh mới nhất sau khi phân loại
- 🏷️ Nhãn phân loại (Garlic/Onion)
- 📈 Độ tin cậy (Confidence %)

### 3. **Thống kê**
- 📊 Biểu đồ tròn số lượng Garlic vs Onion
- 📜 Bảng lịch sử phân loại (timestamp, label, confidence)

### 4. **Điều khiển Thủ công**
- ▶️ Trigger phân loại (không cần đặt quả)
- ↔️ Di chuyển cốc đến vị trí Garlic/Onion
- 🔽 Test Servo (đẩy quả)
- 🎚️ Điều chỉnh góc Servo (0-180°)
- 💡 Bật/Tắt Flash thủ công

### 5. **System Logs**
- 📝 Hiển thị logs từ Master và Slave
- 🎨 Color-coded logs (Master: xanh, Slave: cam, Status: xanh dương, Error: đỏ)
- 🗑️ Xóa logs

---

## 🔧 YÊU CẦU HỆ THỐNG

### Phần cứng:
- **ESP32 Dev Board** (Master)
- **ESP32-CAM** (Slave) + FTDI Programmer (để upload code)
- **BH1750** - Cảm biến ánh sáng
- **LM393** - Cảm biến vật thể
- **28BYJ-48 + ULN2003** - Động cơ bước
- **Servo SG90** hoặc tương tự
- **LED Flash** (nếu ESP32-CAM không có sẵn)

### Phần mềm:
- **Arduino IDE** 1.8.19 hoặc mới hơn
- **ESP32 Board Package** (via Board Manager)
- **Thư viện cần thiết:**
  ```
  - Wire (built-in)
  - BH1750 (by Christopher Laws)
  - ESP32Servo (by Kevin Harrington)
  - AccelStepper (by Mike McCauley)
  - WiFi (ESP32 built-in)
  - WebServer (ESP32 built-in)
  ```
- **Edge Impulse Arduino Library** (trong folder `model CNN`)
- **Web Browser** hiện đại (Chrome, Firefox, Edge)

---

## 📥 CÀI ĐẶT

### Bước 1: Chuẩn bị Code

1. **Giải nén model AI:**
   ```
   model CNN/ei-alecducthien-project-1-arduino-1.0.3.zip
   ```
   Giải nén vào thư mục Arduino libraries (`Documents/Arduino/libraries/`)

2. **Kết nối phần cứng** theo sơ đồ trong `SO_DO_KET_NOI.md`

### Bước 2: Upload Code lên ESP32 Master

1. Mở `master/master.ino` trong Arduino IDE
2. **Chọn Board:** Tools → Board → ESP32 Arduino → ESP32 Dev Module
3. **Chọn Port:** Tools → Port → COM_X (port của ESP32)
4. **Cấu hình WiFi** (nếu cần đổi):
   ```cpp
   const char* WIFI_SSID = "YourWiFiSSID";
   const char* WIFI_PASSWORD = "YourPassword";
   ```
5. Click **Upload**
6. Mở **Serial Monitor** (115200 baud)
7. **Ghi nhớ IP address** hiển thị: ví dụ `192.168.1.100`

### Bước 3: Upload Code lên ESP32-CAM Slave

1. Kết nối ESP32-CAM với FTDI:
   ```
   ESP32-CAM    FTDI
   GND    →     GND
   5V     →     5V
   U0R    →     TX
   U0T    →     RX
   IO0    →     GND (chỉ khi upload)
   ```

2. Mở `slave/slave.ino` trong Arduino IDE
3. **Chọn Board:** Tools → Board → AI Thinker ESP32-CAM
4. **Partition Scheme:** Huge APP (3MB No OTA)
5. Click **Upload**
6. **Ngắt IO0 khỏi GND** sau khi upload
7. **Reset** ESP32-CAM (nút RST hoặc ngắt nguồn)
8. Kết nối UART2 với ESP32 Master:
   ```
   ESP32-CAM       ESP32 Master
   GPIO14 (TX2) →  GPIO16 (RX2)
   GPIO15 (RX2) ←  GPIO17 (TX2)
   GND          →  GND
   ```

### Bước 4: Mở Dashboard

1. Mở file `dashboard/index.html` bằng **Web Browser**
2. Dashboard sẽ tự động mở modal **Settings**
3. Nhập **IP của ESP32 Master** (ví dụ: `192.168.1.100`)
4. Nhấn **Save & Connect**
5. Đợi connection indicator chuyển sang **xanh** (Connected)

---

## 🚀 SỬ DỤNG

### Chế độ Tự động:
1. Đặt quả (hành hoặc tỏi) vào vị trí cảm biến LM393
2. Hệ thống tự động:
   - Phát hiện vật thể
   - Gửi lệnh RUN cho ESP32-CAM
   - Chụp 5 ảnh và chạy AI inference
   - Hiển thị kết quả trên dashboard
   - Xoay cốc đến đúng vị trí
   - Đẩy quả vào cốc

### Chế độ Thủ công (qua Dashboard):

#### Test Phân loại:
1. Nhấn nút **"Trigger Classification"**
2. ESP32-CAM sẽ chụp và phân loại (không cần đặt quả)
3. Xem kết quả trên dashboard

#### Điều khiển Cốc:
1. Nhấn **"Move Cup to Garlic"** hoặc **"Move Cup to Onion"**
2. Stepper motor sẽ xoay 180°

#### Test Servo:
1. Nhấn **"Test Servo Push"**
2. Servo sẽ đẩy từ góc 120° → 0° → 120°

#### Điều chỉnh Servo:
1. Kéo slider **"Servo Angle"** (0-180°)
2. Nhấn **"Set Servo Angle"**
3. Servo sẽ chuyển đến góc đã chọn

#### Điều khiển Flash:
1. Nhấn **"Flash ON"** để bật đèn flash
2. Nhấn **"Flash OFF"** để tắt đèn flash

---

## 🔌 API ENDPOINTS

Dashboard giao tiếp với ESP32 Master qua các HTTP API endpoints:

### `GET /status`
Trả về trạng thái hệ thống real-time.

**Response:**
```json
{
  "lux": 45.3,
  "flash": true,
  "objectPresent": false,
  "cupPosition": "ONION",
  "stepperPos": 0,
  "waitingResult": false
}
```

### `GET /logs`
Trả về logs mới từ hệ thống.

**Response:**
```json
{
  "logs": [
    "[MASTER] RUN command sent",
    "[CAM] Inference complete"
  ]
}
```

### `GET /stats`
Trả về thống kê phân loại.

**Response:**
```json
{
  "garlicCount": 5,
  "onionCount": 3,
  "lastLabel": "garlic",
  "lastConfidence": 0.9234,
  "history": [
    {
      "time": "14:23:45",
      "label": "garlic",
      "confidence": 0.9234
    }
  ]
}
```

### `POST /command`
Gửi lệnh điều khiển.

**Request Body:**
```json
{
  "action": "trigger_run",
  "params": {}
}
```

**Actions:**
- `trigger_run` - Chạy phân loại
- `move_cup_garlic` - Xoay cốc đến Garlic
- `move_cup_onion` - Xoay cốc đến Onion
- `test_servo` - Test servo push
- `set_servo_angle` - Set góc servo (params: `{"angle": 90}`)
- `flash_on` - Bật flash
- `flash_off` - Tắt flash

**Response:**
```json
{
  "status": "OK"
}
```

### `GET /image`
Lấy ảnh JPEG mới nhất.

**Response:** Binary JPEG image

---

## 🐛 XỬ LÝ SỰ CỐ

### Dashboard không kết nối được ESP32:

**Nguyên nhân:**
- ESP32 chưa kết nối WiFi
- IP address nhập sai
- Firewall chặn

**Giải pháp:**
1. Mở Serial Monitor ESP32 Master, kiểm tra:
   ```
   [MASTER] WiFi connected: 192.168.1.100
   [MASTER] HTTP Server started
   ```
2. Ping IP từ máy tính:
   ```bash
   ping 192.168.1.100
   ```
3. Thử truy cập trực tiếp: `http://192.168.1.100/status`
4. Kiểm tra cả máy tính và ESP32 cùng mạng WiFi
5. Tắt Windows Firewall tạm thời để test

### Dashboard hiển thị "Disconnected":

**Nguyên nhân:**
- ESP32 mất kết nối WiFi
- ESP32 bị reset
- Poll interval quá nhanh

**Giải pháp:**
1. Reset ESP32 Master
2. Kiểm tra nguồn điện ESP32 (5V ổn định)
3. Tăng Poll Interval trong Settings (thử 2000ms)

### Không nhận được ảnh:

**Nguyên nhân:**
- ESP32-CAM không gửi ảnh qua UART
- Buffer không đủ lớn
- UART baud rate không khớp

**Giải pháp:**
1. Kiểm tra kết nối UART2 giữa Master và Slave
2. Verify baud rate: 115200 cho cả Master và Slave
3. Thử gửi lệnh `GET_IMAGE` thủ công qua Serial Monitor
4. Kiểm tra logs: `[SLAVE] Image sent (XXXX bytes)`

### Stepper/Servo không hoạt động qua Dashboard:

**Nguyên nhân:**
- Lệnh POST không gửi đúng
- ESP32 không xử lý lệnh
- Phần cứng chưa kết nối

**Giải pháp:**
1. Kiểm tra logs khi nhấn nút điều khiển
2. Test trực tiếp qua Serial Monitor:
   ```
   RUN
   ```
3. Kiểm tra kết nối phần cứng theo `SO_DO_KET_NOI.md`

### Lỗi CORS khi gọi API:

**Nguyên nhân:**
- Browser chặn request từ file:// protocol

**Giải pháp:**
1. Code đã có `server.enableCORS(true)` trong master.ino
2. Nếu vẫn lỗi, mở dashboard bằng local web server:
   ```bash
   # Python 3
   cd dashboard
   python -m http.server 8000
   # Truy cập: http://localhost:8000
   ```

---

## 📊 THÔNG SỐ KỸ THUẬT

- **Poll Interval:** 1000ms (có thể tùy chỉnh 500-5000ms)
- **Max Logs:** 100 dòng
- **Max History:** 20 records
- **Image Buffer:** Max 100KB
- **UART Baud Rate:** 115200
- **HTTP Port:** 80
- **Image Chunk Size:** 1KB

---

## 📝 LƯU Ý

1. **Không upload code khi đang chạy hệ thống** - Ngắt nguồn trước
2. **Nguồn điện riêng cho Motor/Servo** - Tránh nhiễu cho ESP32
3. **GND chung** - Tất cả module phải nối GND chung
4. **WiFi ổn định** - ESP32 cần WiFi mạnh để hoạt động tốt
5. **Serial Monitor** - Nên mở để debug khi có vấn đề
6. **Refresh Dashboard** - Nhấn F5 nếu giao diện bị lỗi

---

## 🎓 TIPS CHO DEMO

1. **Chuẩn bị trước:**
   - Test toàn bộ hệ thống 5-10 phút trước demo
   - Kiểm tra ánh sáng phòng (đủ sáng cho cảm biến)
   - Chuẩn bị vài quả hành và tỏi mẫu

2. **Trong khi demo:**
   - Giữ dashboard mở trên màn hình lớn
   - Giải thích từng panel khi có dữ liệu mới
   - Show real-time logs để thấy giao tiếp Master-Slave
   - Demo cả tự động và thủ công

3. **Nếu gặp lỗi:**
   - Giữ bình tĩnh, check logs
   - Dùng manual control để demo tiếp
   - Giải thích lỗi một cách kỹ thuật (bonus points!)

---

## 🤝 HỖ TRỢ

Nếu gặp vấn đề:
1. Check Serial Monitor của cả Master và Slave
2. Xem logs trong Dashboard
3. Kiểm tra lại kết nối phần cứng
4. Đọc phần "Xử lý sự cố" ở trên

---

## 📄 GIẤY PHÉP

Dự án này được tạo cho mục đích học tập và demo.

---

**Chúc bạn demo thành công! 🎉**

