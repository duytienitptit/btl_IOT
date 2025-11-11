# SƠ ĐỒ KẾT NỐI DÂY - HỆ THỐNG PHÂN LOẠI TRÁI CÂY

## TỔNG QUAN
- **ESP32 Master**: Điều khiển toàn bộ hệ thống
- **ESP32-CAM Slave**: Chụp ảnh và chạy mô hình AI
- **Cảm biến ánh sáng BH1750**: Đo độ sáng môi trường
- **Cảm biến vật thể LM393**: Phát hiện vật thể
- **Động cơ bước 28BYJ-48 + ULN2003**: Xoay cốc đựng
- **Servo**: Đẩy quả vào cốc

---

## 1. KẾT NỐI ESP32 MASTER ↔ ESP32-CAM SLAVE (UART2)

### ESP32 Master:
- **GPIO17 (TX2)** → **ESP32-CAM GPIO15 (RX2)**
- **GPIO16 (RX2)** ← **ESP32-CAM GPIO14 (TX2)**
- **GND** → **GND** (chung)

### ESP32-CAM Slave:
- **GPIO4** → **LED Flash** (nếu có)
- **5V** → Nguồn 5V ổn định (riêng hoặc chung)
- **GND** → GND chung

---

## 2. CẢM BIẾN ÁNH SÁNG BH1750 (I2C)

### BH1750 Module:
- **VCC** → **ESP32 3.3V**
- **GND** → **ESP32 GND**
- **SDA** → **ESP32 GPIO21** (SDA mặc định)
- **SCL** → **ESP32 GPIO22** (SCL mặc định)

**Lưu ý**: BH1750 chạy ở 3.3V, không dùng 5V cho SDA/SCL.

---

## 3. CẢM BIẾN VẬT THỂ LM393 (Digital Output)

### LM393 Module:
- **VCC** → **ESP32 3.3V** (hoặc 5V nếu module hỗ trợ)
- **GND** → **ESP32 GND**
- **DO (Digital Output)** → **ESP32 GPIO34** (chỉ input, không output)
- **AO (Analog Output)** → Không dùng

**Lưu ý**: GPIO34 chỉ đọc được, không thể output. Nếu cần output, dùng GPIO khác.

---

## 4. ĐỘNG CƠ BƯỚC 28BYJ-48 + DRIVER ULN2003

### ULN2003 Driver Board:
- **VCC (Power)** → **Nguồn 5V riêng** (khuyến nghị 5V 2A trở lên)
- **GND (Power)** → **ESP32 GND** (chung)
- **IN1** → **ESP32 GPIO18**
- **IN2** → **ESP32 GPIO19**
- **IN3** → **ESP32 GPIO23**
- **IN4** → **ESP32 GPIO33**

### 28BYJ-48 Motor:
- **5 dây motor** → Cắm vào **OUT1, OUT2, OUT3, OUT4** trên board ULN2003
- **Thứ tự dây**: Thường là đỏ, cam, vàng, hồng, xanh (kiểm tra datasheet motor)

**Lưu ý**: 
- Nguồn cho ULN2003 nên riêng để tránh nhiễu
- Nếu motor quay ngược chiều, đảo thứ tự IN1-IN4 trong code hoặc cắm lại dây motor

---

## 5. SERVO (ĐẨY QUẢ)

### Servo Motor:
- **VCC (Red)** → **Nguồn 5V riêng** (khuyến nghị 5V ổn định, có thể chung với ULN2003)
- **GND (Black/Brown)** → **ESP32 GND** (chung)
- **Signal (Yellow/Orange)** → **ESP32 GPIO26**

**Lưu ý**:
- Servo cần nguồn 5V ổn định, không nên dùng 5V từ ESP32
- Nếu servo lớn, dùng nguồn riêng hoặc BEC (Battery Eliminator Circuit)
- GPIO26 hỗ trợ PWM, phù hợp cho servo

---

## 6. NGUỒN ĐIỆN

### ESP32 Master:
- **5V** → USB hoặc pin 5V
- **GND** → GND chung

### ESP32-CAM:
- **5V** → Nguồn 5V ổn định (riêng hoặc chung)
- **GND** → GND chung

### Nguồn riêng cho Motor/Servo:
- **5V 2A+** → Cấp cho ULN2003 và Servo
- **GND** → Nối chung với ESP32 GND

**Lưu ý**: Tất cả GND phải nối chung (common ground).

---

## TÓM TẮT CHÂN GPIO ESP32 MASTER

| Chức năng | GPIO | Hướng | Ghi chú |
|-----------|------|-------|---------|
| UART2 TX → CAM | 17 | Output | Gửi lệnh đến ESP32-CAM |
| UART2 RX ← CAM | 16 | Input | Nhận log từ ESP32-CAM |
| I2C SDA (BH1750) | 21 | I/O | Cảm biến ánh sáng |
| I2C SCL (BH1750) | 22 | I/O | Cảm biến ánh sáng |
| LM393 DO | 34 | Input | Chỉ đọc, phát hiện vật thể |
| Stepper IN1 | 18 | Output | Điều khiển động cơ bước |
| Stepper IN2 | 19 | Output | Điều khiển động cơ bước |
| Stepper IN3 | 23 | Output | Điều khiển động cơ bước |
| Stepper IN4 | 33 | Output | Điều khiển động cơ bước |
| Servo Signal | 26 | Output (PWM) | Điều khiển servo |

---

## TÓM TẮT CHÂN GPIO ESP32-CAM SLAVE

| Chức năng | GPIO | Hướng | Ghi chú |
|-----------|------|-------|---------|
| UART2 RX ← Master | 15 | Input | Nhận lệnh từ Master |
| UART2 TX → Master | 14 | Output | Gửi log đến Master |
| LED Flash | 4 | Output | Điều khiển đèn flash |

---

## SƠ ĐỒ KẾT NỐI TÓM TẮT

```
                    ┌─────────────┐
                    │  ESP32     │
                    │  MASTER    │
                    └─────┬───────┘
                          │
        ┌─────────────────┼─────────────────┐
        │                 │                 │
        │                 │                 │
    ┌───▼───┐        ┌───▼───┐        ┌───▼───┐
    │ BH1750│        │ LM393 │        │Servo  │
    │ (I2C) │        │ (DO)  │        │(GPIO26)│
    └───────┘        └───────┘        └───────┘
        │                 │                 │
    SDA:21            DO:34            Sig:26
    SCL:22                                │
                                         │
                                    ┌────▼────┐
                                    │ 5V PSU  │
                                    │ (Riêng) │
                                    └────┬────┘
                                         │
                                    ┌────▼────┐
                                    │ULN2003  │
                                    │(GPIO    │
                                    │18,19,   │
                                    │23,33)   │
                                    └────┬────┘
                                         │
                                    ┌────▼────┐
                                    │28BYJ-48 │
                                    │ Stepper │
                                    └─────────┘

        ┌─────────────┐
        │  ESP32-CAM  │
        │   SLAVE     │
        └─────┬───────┘
              │
        UART2:│
        TX:14 │
        RX:15 │
              │
        ┌─────▼──────┐
        │  ESP32     │
        │  MASTER    │
        │  (UART2)   │
        └────────────┘
```

---

## LƯU Ý QUAN TRỌNG

1. **Nguồn điện**:
   - ESP32 Master: 5V qua USB hoặc pin 5V
   - ESP32-CAM: 5V ổn định riêng (khuyến nghị)
   - Motor/Servo: 5V 2A+ riêng để tránh nhiễu

2. **GND chung**: Tất cả GND phải nối chung (common ground)

3. **Nhiễu điện**:
   - Dùng dây ngắn cho tín hiệu
   - Tách nguồn motor/servo khỏi ESP32
   - Có thể thêm tụ lọc nguồn

4. **I2C**:
   - Nếu dây dài >30cm, thêm điện trở pull-up 4.7kΩ (nếu module chưa có)

5. **GPIO34**: Chỉ đọc được, không thể output. Phù hợp cho LM393 DO.

---

## KIỂM TRA SAU KHI LẮP

1. ✅ Kiểm tra nguồn: Tất cả module có điện
2. ✅ Kiểm tra GND: Tất cả GND nối chung
3. ✅ Test BH1750: Đọc được giá trị lux
4. ✅ Test LM393: Phát hiện vật thể khi đưa vào
5. ✅ Test UART2: Master và Slave giao tiếp được
6. ✅ Test Stepper: Quay đúng 180 độ
7. ✅ Test Servo: Quay từ 120 → 0 → 120

---

**Ngày tạo**: $(date)
**Phiên bản**: 1.0

