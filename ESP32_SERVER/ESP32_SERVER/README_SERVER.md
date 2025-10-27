# 🔥 ESP32 CoAP to Firebase Server

Server Python nhận dữ liệu từ ESP32 qua CoAP và đẩy lên Firebase Realtime Database.

## 📋 Yêu cầu

- Python 3.8+
- Firebase Project với Realtime Database
- File JSON service account từ Firebase

## 🚀 Cài đặt

### 1. Clone/Download code

```bash
mkdir esp32_server
cd esp32_server
```

### 2. Cài đặt thư viện

```bash
pip install -r requirements.txt
```

Hoặc:

```bash
pip install aiocoap firebase-admin
```

### 3. Lấy Firebase Service Account Key

1. Vào [Firebase Console](https://console.firebase.google.com/)
2. Chọn project của bạn
3. ⚙️ Project Settings → Service Accounts
4. Click "Generate new private key"
5. Download file JSON → Đổi tên thành `serviceAccountKey.json`
6. Copy vào thư mục server

### 4. Cấu hình server

Mở file `coap_firebase_server.py`, sửa dòng:

```python
COAP_SERVER_IP = "192.168.100.162"  # IP máy chạy server
COAP_SERVER_PORT = 5683
FIREBASE_CRED_FILE = "serviceAccountKey.json"  # Tên file JSON
FIREBASE_DB_URL = "https://your-project.firebaseio.com/"  # URL Firebase
```

**Lấy Firebase Database URL:**
- Vào Firebase Console
- Realtime Database → Copy URL (dạng: `https://xxx-default-rtdb.firebaseio.com/`)

## ▶️ Chạy server

```bash
python coap_firebase_server.py
```

### Output khi chạy thành công:

```
============================================================
  🚀 ESP32 CoAP → Firebase Server
============================================================
✅ Firebase connected successfully!
   Database URL: https://temp-9e260-default-rtdb.firebaseio.com/

✅ CoAP server started successfully!
   Listening on: coap://192.168.100.162:5683
   Endpoint: /sensor
   Method: POST
   Firebase: ✅ Enabled

⏳ Waiting for data from ESP32...
   Press Ctrl+C to stop
```

## 📊 Output khi nhận dữ liệu

```
============================================================
📩 Message #1 received
============================================================
⏰ Time: 2025-01-15 14:30:45
📦 Raw payload: {"temperature": 28.5, "humidity": 65.2}
🌡️  Temperature: 28.5°C
💧 Humidity: 65.2%
💾 Saved to sensor_data.log
🔥 Pushed to Firebase (Key: -NxYz123ABC)
============================================================
```

## 📁 Files được tạo

### `sensor_data.log`
File log lưu tất cả dữ liệu nhận được:

```json
{"timestamp": "2025-01-15 14:30:45", "temperature": 28.5, "humidity": 65.2, "message_number": 1}
{"timestamp": "2025-01-15 14:30:55", "temperature": 28.3, "humidity": 65.5, "message_number": 2}
```

## 🔥 Cấu trúc dữ liệu trên Firebase

```
your-database/
└── sensors/
    ├── -NxYz123ABC/
    │   ├── timestamp: "2025-01-15 14:30:45"
    │   ├── temperature: 28.5
    │   ├── humidity: 65.2
    │   └── device: "ESP32_DataLogger"
    ├── -NxYz456DEF/
    │   ├── timestamp: "2025-01-15 14:30:55"
    │   ├── temperature: 28.3
    │   ├── humidity: 65.5
    │   └── device: "ESP32_DataLogger"
    └── ...
```

## 🧪 Test server

### Test bằng CoAP client:

```bash
# Linux/Mac
echo -n '{"temperature": 25.5, "humidity": 60.0}' | coap-client -m post -t json coap://192.168.100.162:5683/sensor

# Python test script
python test_coap_client.py
```

### Test bằng browser (GET request):

```
coap://192.168.100.162:5683/sensor
```

Sẽ trả về:
```json
{
  "status": "running",
  "messages_received": 10,
  "firebase_enabled": true,
  "endpoint": "/sensor",
  "method": "POST"
}
```

## 🐛 Troubleshooting

### ❌ Port 5683 already in use

```bash
# Windows
netstat -ano | findstr :5683
taskkill /PID <PID> /F

# Linux/Mac
lsof -ti:5683 | xargs kill -9
```

### ❌ Firebase connection failed

Kiểm tra:
1. File `serviceAccountKey.json` có đúng không?
2. Firebase Database URL có đúng không?
3. Realtime Database đã được enable chưa?
4. Có kết nối internet không?

### ❌ No data received from ESP32

Kiểm tra:
1. ESP32 và server có cùng mạng LAN không?
2. IP server trong ESP32 có đúng không? (chạy `idf.py menuconfig`)
3. Firewall có chặn port 5683 không?
4. Ping thử: `ping 192.168.100.162`

## 📝 Thay đổi cấu hình

### Đổi IP/Port server:

Trong `coap_firebase_server.py`:
```python
COAP_SERVER_IP = "0.0.0.0"  # Lắng nghe tất cả interfaces
COAP_SERVER_PORT = 5683
```

### Đổi Firebase path:

Trong `coap_firebase_server.py`, dòng:
```python
ref = db.reference("sensors")  # Đổi thành "my_data", "readings", etc.
```

### Disable Firebase (chỉ lưu log):

Comment dòng trong file:
```python
# firebase_enabled = init_firebase()
firebase_enabled = False
```

## 🔒 Bảo mật

⚠️ **QUAN TRỌNG:**
- **KHÔNG** commit file `serviceAccountKey.json` lên GitHub/GitLab
- Thêm vào `.gitignore`:
  ```
  serviceAccountKey.json
  *.json
  *.log
  ```

## 📊 Monitoring

Xem realtime trên Firebase Console:
1. Vào Firebase Console → Realtime Database
2. Xem dữ liệu update realtime từ ESP32

## 🎯 Tính năng

- ✅ Nhận POST request từ ESP32
- ✅ Parse JSON payload
- ✅ Validate dữ liệu
- ✅ Lưu log ra file `sensor_data.log`
- ✅ Đẩy dữ liệu lên Firebase Realtime Database
- ✅ Error handling đầy đủ
- ✅ Chạy được ngay cả khi Firebase lỗi
- ✅ Đếm số message nhận được
- ✅ Timestamp chính xác

## 📞 Support

Gặp lỗi? Tạo Issue hoặc liên hệ!

---

**Happy Coding! 🚀**