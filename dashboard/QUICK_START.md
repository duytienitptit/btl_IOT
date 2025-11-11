# ⚡ Quick Start Guide - Dashboard Demo

## 🚀 5-Minute Setup

### Step 1: Upload Code (5 phút)

**ESP32 Master:**

```
1. Arduino IDE → Open: master/master.ino
2. Board: ESP32 Dev Module
3. Port: COMx
4. Click Upload
5. Serial Monitor (115200) → Ghi IP: _______________
```

**ESP32-CAM Slave:**

```
1. Kết nối FTDI (IO0 → GND khi upload)
2. Arduino IDE → Open: slave/slave.ino
3. Board: AI Thinker ESP32-CAM
4. Partition: Huge APP (3MB No OTA)
5. Click Upload
6. Ngắt IO0, Reset, kết nối UART với Master
```

---

### Step 2: Open Dashboard (30 giây)

```
1. Double-click: dashboard/index.html
2. Settings → Nhập IP: _______________
3. Save & Connect
4. Đợi indicator xanh ✅
```

---

### Step 3: Test Functions (2 phút)

**✅ Test 1: Flash Control**

- Click "Flash ON" → LED sáng
- Click "Flash OFF" → LED tắt

**✅ Test 2: Servo**

- Click "Test Servo Push"
- Servo quay 120° → 0° → 120°

**✅ Test 3: Stepper**

- Click "Move Cup to Garlic"
- Stepper quay 180°

**✅ Test 4: Image Capture**

- Click "Capture Test Image"
- Ảnh hiển thị trong Image Viewer

**✅ Test 5: Classification**

- Click "Trigger Classification"
- Đợi 10s → Xem kết quả

---

## 🎯 Demo Script

### 1. Giới thiệu (30s)

> "Đây là hệ thống phân loại trái cây tự động sử dụng IoT và AI.
> Dashboard web giúp giám sát và điều khiển toàn bộ hệ thống real-time."

**Show:** Connection indicator xanh, Real-time status panel

---

### 2. Demo Tự động (2 phút)

> "Hệ thống hoạt động tự động. Khi đặt quả vào, nó tự phát hiện,
> chụp ảnh, phân loại bằng AI, và phân phối vào đúng cốc."

**Actions:**

1. Đặt quả hành vào cảm biến
2. **Point to:** Object Status → YES
3. **Point to:** Logs → "RUN command sent"
4. **Point to:** Processing Status → YES (đang chạy)
5. **Wait 10s** → Kết quả xuất hiện
6. **Point to:** Image với label "Onion"
7. **Point to:** Stepper quay, Servo đẩy
8. **Point to:** Statistics chart tăng Onion count

---

### 3. Demo Manual Control (2 phút)

> "Dashboard cũng cho phép điều khiển thủ công từng bộ phận."

**Actions:**

1. Click "Flash ON" → **Point to:** Flash status
2. Click "Move Cup to Garlic" → **Point to:** Stepper quay
3. Kéo Servo slider → Click "Set" → **Show:** Servo chuyển góc
4. Click "Test Servo Push" → **Show:** Đẩy quả motion

---

### 4. Demo Monitoring (1 phút)

> "Dashboard giám sát tất cả cảm biến real-time và lưu lịch sử."

**Show:**

- **Light sensor:** Che tay → Lux giảm → Flash tự động bật
- **Statistics:** Pie chart với số liệu
- **History table:** Tất cả phân loại trước đó
- **Logs viewer:** Communication giữa Master-Slave

---

### 5. Tech Highlights (1 phút)

> "Về mặt kỹ thuật, hệ thống này sử dụng:"

- ✅ **Edge AI**: CNN model chạy local trên ESP32-CAM
- ✅ **IoT Communication**: WiFi + HTTP REST API
- ✅ **Master-Slave Architecture**: UART protocol
- ✅ **Real-time Dashboard**: Auto-refresh mỗi giây
- ✅ **Sensor Fusion**: Ánh sáng + Vật thể + Camera

---

## 🎮 Control Panel Cheatsheet

| Nút                       | Chức năng         | Kết quả mong đợi                  |
| ------------------------- | ----------------- | --------------------------------- |
| 🟢 Trigger Classification | Chạy AI phân loại | 5x inference → Label + Confidence |
| ⬅️ Move Cup to Garlic     | Xoay cốc trái     | Stepper 180° CCW                  |
| ➡️ Move Cup to Onion      | Xoay cốc phải     | Stepper 180° CW                   |
| 📦 Test Servo Push        | Test đẩy quả      | Servo 120° → 0° → 120°            |
| 🎚️ Set Servo Angle        | Điều chỉnh góc    | Servo → angle đã chọn             |
| 💡 Flash ON               | Bật đèn           | LED flash sáng                    |
| 🌑 Flash OFF              | Tắt đèn           | LED flash tắt                     |
| 📷 Capture Test Image     | Chụp ảnh thử      | Ảnh hiển thị                      |

---

## 📊 Status Panel Cheatsheet

| Field        | Giá trị thường | Ý nghĩa                 |
| ------------ | -------------- | ----------------------- |
| Light (Lux)  | 40-100         | Ánh sáng môi trường     |
| Flash        | ON/OFF         | Trạng thái đèn flash    |
| Object       | YES/NO         | Có vật thể hay không    |
| Cup Position | GARLIC/ONION   | Vị trí cốc hiện tại     |
| Stepper Pos  | 0, 2048, -2048 | Vị trí motor (steps)    |
| Processing   | YES/NO         | Đang xử lý AI hay không |

---

## 🐛 Emergency Fixes

### ❌ "Disconnected" đỏ:

```
1. Check Serial Monitor → IP có đúng không?
2. Ping IP từ máy tính
3. Reset ESP32
4. Re-enter IP trong Settings
```

### ❌ Không có ảnh:

```
1. Check UART connections (TX↔RX, GND)
2. Restart ESP32-CAM
3. Click "Capture Test Image" để test
```

### ❌ Servo/Stepper không động:

```
1. Check nguồn điện (5V riêng)
2. Check GPIO connections
3. Test bằng nút manual control
4. Xem logs có lỗi gì
```

### ❌ Dashboard lag:

```
1. Settings → Tăng Poll Interval → 2000ms
2. Refresh page (F5)
3. Clear browser cache
```

---

## 💡 Pro Tips

### Tip 1: Lighting

> Phòng cần đủ sáng (>60 lux) để AI chính xác hơn

### Tip 2: Positioning

> Đặt quả đúng giữa để camera capture tốt

### Tip 3: Wait Time

> Inference mất ~10s (5 runs), đừng rush

### Tip 4: Logs

> Luôn để Logs panel visible - debug nhanh nhất

### Tip 5: Backup Plan

> Nếu Auto fail → Dùng Manual controls demo tiếp

---

## 📋 Pre-Demo Checklist

**15 phút trước demo:**

- [ ] Upload code mới nhất
- [ ] Test WiFi connection
- [ ] Verify IP address
- [ ] Open dashboard và connect
- [ ] Test 1 lần auto classification
- [ ] Test manual controls
- [ ] Chuẩn bị 3-5 mẫu garlic/onion
- [ ] Charge laptop/tablet
- [ ] Có dây USB dự phòng
- [ ] Screenshot dashboard (backup nếu crash)

**5 phút trước demo:**

- [ ] Dashboard connected (indicator xanh)
- [ ] Status panel hiển thị đúng
- [ ] Logs clean (Clear logs)
- [ ] Statistics reset (hoặc giữ nếu muốn show history)
- [ ] Test 1 sample nhanh
- [ ] Ready!

---

## 🎤 Sample Talking Points

### Opening:

> "Xin chào, hôm nay em xin giới thiệu hệ thống phân loại trái cây
> tự động sử dụng IoT và trí tuệ nhân tạo."

### Technical:

> "Hệ thống gồm 2 ESP32: Master điều khiển sensors và actuators,
> Slave chạy CNN model. Dashboard web kết nối qua WiFi để monitoring
> và remote control."

### Demo:

> "Bây giờ em sẽ demo. Khi đặt quả vào, các bạn thấy Object sensor
> phát hiện, gửi lệnh chụp ảnh, AI phân loại, và tự động phân phối."

### Highlight:

> "Điểm đặc biệt là AI chạy local trên thiết bị (Edge AI), không
> cần internet, và dashboard real-time giúp giám sát toàn bộ quá trình."

### Closing:

> "Dashboard này giúp demo tính năng một cách trực quan, đồng thời
> cho phép điều khiển và debug dễ dàng. Em xin cảm ơn!"

---

## ⏱️ Timing

| Phần            | Thời gian | Cumulative |
| --------------- | --------- | ---------- |
| Giới thiệu      | 30s       | 0:30       |
| Demo tự động    | 2 phút    | 2:30       |
| Demo manual     | 2 phút    | 4:30       |
| Monitoring      | 1 phút    | 5:30       |
| Tech highlights | 1 phút    | 6:30       |
| Q&A             | 3-4 phút  | 10:00      |

**Total:** ~10 phút (ideal cho presentation)

---

## 📱 URLs to Remember

```
Dashboard: file:///path/to/dashboard/index.html
ESP32 Status: http://192.168.x.x/status
ESP32 Logs: http://192.168.x.x/logs
ESP32 Stats: http://192.168.x.x/stats
ESP32 Image: http://192.168.x.x/image
```

---

## 🎯 Success Criteria

Demo thành công nếu:

- ✅ Dashboard connected và hiển thị data
- ✅ Auto classification hoạt động (1 lần)
- ✅ Manual controls hoạt động (2-3 nút)
- ✅ Image capture hiển thị được
- ✅ Statistics cập nhật đúng
- ✅ Giải thích được technical points

**Bonus:**

- 🌟 Demo được sensor fusion (light + object)
- 🌟 Show được logs real-time
- 🌟 Trả lời Q&A tự tin

---

**Chúc bạn demo xuất sắc! 💪🎉**

---

**Last Check:** **\_** phút trước demo  
**Status:** ☐ Ready ☐ Need fixes  
**Notes:** ****************\_****************
