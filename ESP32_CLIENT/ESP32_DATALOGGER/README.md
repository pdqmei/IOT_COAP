# 🌡️ ESP32 DataLogger - CoAP + Firebase

Dự án IoT hoàn chỉnh: ESP32 → CoAP → Python Server → Firebase

## 📁 Cấu trúc thư mục

```
ESP32_DATALOGGER/
├── CMakeLists.txt
├── sdkconfig
├── main/
│   ├── CMakeLists.txt
│   ├── idf_component.yml          ← CoAP dependency
│   ├── Kconfig.projbuild          ← WiFi config qua menuconfig
│   └── main.c
└── components/
    └── datalogger/
        ├── CMakeLists.txt
        ├── include/
        │   ├── wifi_manager.h
        │   ├── i2c_config.h
        │   ├── sht31.h
        │   ├── lcd1602.h
        │   └── coap_client.h
        └── src/
            ├── wifi_manager.c
            ├── i2c_config.c
            ├── sht31.c
            ├── lcd1602.c
            └── coap_client.c
```

## 🔌 Sơ đồ đấu nối

```
ESP32          SHT31       LCD1602
-----          -----       -------
3.3V    --->   VCC   --->  VCC
GND     --->   GND   --->  GND
GPIO21  --->   SDA   --->  SDA
GPIO22  --->   SCL   --->  SCL
```

## 🚀 Cài đặt và chạy

### 1️⃣ Clone project

```bash
git clone <repo-url>
cd ESP32_DATALOGGER
```

### 2️⃣ Cấu hình WiFi và Server

```bash
idf.py menuconfig
```

Vào **ESP32 DataLogger Configuration**:
- `WiFi SSID`: Tên WiFi của bạn
- `WiFi Password`: Mật khẩu WiFi
- `CoAP Server IP`: `192.168.100.162` (IP máy chạy Python server)
- `CoAP Server Port`: `5683`

Nhấn `S` (Save) → `Q` (Quit)

### 3️⃣ Build và Flash

```bash
# Build
idf.py build

# Flash và monitor
idf.py -p COM3 flash monitor
```

Thay `COM3` bằng port của bạn:
- Windows: `COM3`, `COM4`, ...
- Linux: `/dev/ttyUSB0`
- macOS: `/dev/cu.usbserial-*`

### 4️⃣ Chạy Python CoAP Server

```bash
cd python_server
python coap_server.py
```

Server sẽ:
- ✅ Lắng nghe CoAP trên port 5683
- ✅ Nhận dữ liệu từ ESP32
- ✅ Lưu log ra file `sensor_data.log`
- ✅ Đẩy lên Firebase Realtime Database

## 📊 Output mẫu

### ESP32 Serial Monitor:
```
I (2345) WIFI: ✅ Connected! IP: 192.168.100.100
I (2346) I2C: ✅ I2C initialized (SDA:21, SCL:22)
I (2347) LCD: ✅ LCD initialized
I (2348) COAP: ✅ CoAP initialized
I (2349) MAIN: [5/5] Ready!

🔄 Loop #1
I (3000) SHT31: 🌡️ 28.5°C  💧 65.2%
I (3001) LCD: 📺 Temp: 28.5C | Hum: 65.2%
I (3002) COAP: 📤 POST coap://192.168.100.162:5683/sensor
I (3003) COAP:    Payload: {"temperature": 28.5, "humidity": 65.2}
I (3500) COAP: 📩 Response: 2.05
I (3501) COAP:    Server: OK - Data received
```

### Python Server:
```
🔥 Connected to Firebase Realtime Database
🚀 CoAP server is running on coap://0.0.0.0:5683/sensor
Waiting for data from ESP32...

📩 [POST] Received payload: {"temperature": 28.5, "humidity": 65.2}
✅ Data pushed to Firebase
```

### LCD Display:
```
┌────────────────┐
│Temp: 28.5C     │
│Hum: 65.2%      │
└────────────────┘
```

## 🐛 Troubleshooting

### ❌ Build failed: Component "espressif/coap" not found

**Giải pháp:**
```bash
# Kiểm tra file main/idf_component.yml tồn tại
# Nếu không có, tạo file với nội dung:
dependencies:
  espressif/coap:
    version: "^4.3.5"

# Sau đó:
rm -rf build managed_components
idf.py build
```

### ❌ WiFi không kết nối

**Kiểm tra:**
1. SSID và password đã đúng chưa? (`idf.py menuconfig`)
2. ESP32 có trong phạm vi WiFi không?
3. Build lại sau khi đổi config: `idf.py build flash`

### ❌ SHT31 không đọc được

**Kiểm tra:**
1. Dây SDA/SCL đấu đúng GPIO21/22 chưa?
2. Nguồn 3.3V có đủ không?
3. Test với I2C scanner xem địa chỉ 0x44 có phản hồi không

### ❌ LCD không hiển thị

**Giải pháp:**
1. Kiểm tra địa chỉ I2C (có thể là 0x3F thay vì 0x27)
   - Sửa trong `components/datalogger/include/lcd1602.h`:
   ```c
   #define LCD_ADDR  0x3F  // Thay vì 0x27
   ```
2. Xoay biến trở trên module I2C để tăng độ tương phản
3. Kiểm tra backlight có sáng không

### ❌ CoAP không gửi được

**Kiểm tra:**
1. Server Python có đang chạy không?
2. Ping thử IP server: `ping 192.168.100.162`
3. Firewall có chặn port 5683 không?
4. ESP32 và server có cùng mạng LAN không?

## 📝 Thay đổi cấu hình

### Đổi WiFi/Server mà không sửa code:
```bash
idf.py menuconfig
idf.py build flash
```

### Đổi chu kỳ đo (mặc định 10 giây):
Sửa trong `main/main.c`:
```c
#define INTERVAL_MS 5000  // 5 giây
```

### Đổi địa chỉ I2C của LCD:
Sửa trong `components/datalogger/include/lcd1602.h`:
```c
#define LCD_ADDR  0x3F  // Nếu LCD dùng 0x3F
```

## 🎯 Tính năng

- ✅ Đọc nhiệt độ + độ ẩm từ SHT31 mỗi 10 giây
- ✅ Hiển thị realtime trên LCD1602
- ✅ Gửi JSON qua CoAP POST
- ✅ Server Python nhận và đẩy lên Firebase
- ✅ Auto-reconnect WiFi
- ✅ Cấu hình qua menuconfig (không cần sửa code)

## 📦 Dependencies

- ESP-IDF v5.5+
- Component: `espressif/coap` v4.3.5 (tự động tải)

## 🔗 Python Server

Server Python yêu cầu:
```bash
pip install aiocoap firebase-admin
```

Cấu hình Firebase:
1. Tải file JSON service account từ Firebase Console
2. Đặt trong folder `python_server/`
3. Cập nhật đường dẫn trong `coap_server.py`

## 📄 License

MIT License

## 👨‍💻 Support

Gặp vấn đề? Tạo Issue hoặc Pull Request!

---

**Happy Coding! 🎉**