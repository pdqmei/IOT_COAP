#!/usr/bin/env python3
"""
ESP32 CoAP to Firebase Server
Nhận dữ liệu từ ESP32 qua CoAP (bao gồm trạng thái relay/quạt) và đẩy lên Firebase
"""

import asyncio
import json
import datetime
from aiocoap import *
from aiocoap.resource import Resource, Site
import firebase_admin
from firebase_admin import credentials, db

# ==================== CẤU HÌNH ====================
COAP_SERVER_IP = "196.169.3.22"  # Thay bằng IP máy bạn
COAP_SERVER_PORT = 5683
FIREBASE_CRED_FILE = "esp32fb-336f3-firebase-adminsdk-fbsvc-009e51cfe4.json"
FIREBASE_DB_URL = "https://esp32fb-336f3-default-rtdb.firebaseio.com/"

# ==================== KHỞI TẠO FIREBASE ====================
def init_firebase():
    """Kết nối đến Firebase Realtime Database"""
    try:
        cred = credentials.Certificate(FIREBASE_CRED_FILE)
        firebase_admin.initialize_app(cred, {
            'databaseURL': FIREBASE_DB_URL
        })
        print(" Firebase connected successfully!")
        print(f"   Database URL: {FIREBASE_DB_URL}")
        return True
    except Exception as e:
        print(f" Firebase connection failed: {e}")
        print("  Server will run without Firebase")
        return False

# ==================== COAP RESOURCE ====================
class SensorResource(Resource):
    """CoAP Resource xử lý POST request từ ESP32"""
    
    def __init__(self, firebase_enabled):
        super().__init__()
        self.firebase_enabled = firebase_enabled
        self.message_count = 0
    
    async def render_post(self, request):
        """Xử lý POST request"""
        try:
            # Parse payload
            payload_str = request.payload.decode('utf-8')
            self.message_count += 1
            
            print(f"\n{'='*70}")
            print(f" Message #{self.message_count} received")
            print(f"{'='*70}")
            print(f" Time: {datetime.datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
            print(f" Raw payload: {payload_str}")
            
            # Parse JSON
            data = json.loads(payload_str)
            temp = data.get('temperature')
            hum = data.get('humidity')
            fan = data.get('fan', 'UNKNOWN')  # Mới: Nhận trạng thái quạt
            
            # Hiển thị dữ liệu với icon
            print(f"🌡️  Temperature: {temp}°C")
            print(f"💧 Humidity: {hum}%")
            
            # Hiển thị trạng thái quạt với màu
            if fan == "ON":
                print(f" Fan Status: {fan} (Cooling active)")
            elif fan == "OFF":
                print(f" Fan Status: {fan} (Standby)")
            else:
                print(f" Fan Status: {fan}")
            
            # Logic cảnh báo
            if temp and temp > 32:
                print(f" WARNING: High temperature detected!")
            if hum and hum > 80:
                print(f" WARNING: High humidity detected!")
            
            # Lưu vào file log
            timestamp = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
            with open("sensor_data.log", "a", encoding="utf-8") as f:
                log_entry = {
                    "timestamp": timestamp,
                    "temperature": temp,
                    "humidity": hum,
                    "fan_status": fan,  # Mới: Lưu trạng thái quạt
                    "message_number": self.message_count
                }
                f.write(json.dumps(log_entry) + "\n")
            print(" Saved to sensor_data.log")
            
            # Đẩy lên Firebase
            if self.firebase_enabled:
                try:
                    ref = db.reference("sensors")
                    new_data = {
                        "timestamp": timestamp,
                        "temperature": temp,
                        "humidity": hum,
                        "fan_status": fan,  # Mới: Đẩy trạng thái quạt lên Firebase
                        "device": "ESP32_DataLogger"
                    }
                    result = ref.push(new_data)
                    print(f"  Pushed to Firebase (Key: {result.key})")
                except Exception as e:
                    print(f" Firebase push failed: {e}")
            
            print(f"{'='*70}\n")
            
            # Trả về response cho ESP32
            response_text = f"OK - Data received (Fan: {fan})"
            return Message(code=CONTENT, payload=response_text.encode())
            
        except json.JSONDecodeError as e:
            error_msg = f"Invalid JSON: {e}"
            print(f" {error_msg}")
            return Message(code=BAD_REQUEST, payload=error_msg.encode())
        
        except Exception as e:
            error_msg = f"Error: {e}"
            print(f" {error_msg}")
            return Message(code=INTERNAL_SERVER_ERROR, payload=error_msg.encode())
    
    async def render_get(self, request):
        """Xử lý GET request (test endpoint)"""
        info = {
            "status": "running",
            "messages_received": self.message_count,
            "firebase_enabled": self.firebase_enabled,
            "endpoint": "/sensor",
            "method": "POST",
            "accepts": ["temperature", "humidity", "fan"]
        }
        return Message(code=CONTENT, 
                      payload=json.dumps(info).encode())

# ==================== MAIN SERVER ====================
async def main():
    print("\n" + "="*70)
    print(" ESP32 CoAP → Firebase Server (with Relay Control)")
    print("="*70)
    
    # Khởi tạo Firebase
    firebase_enabled = init_firebase()
    
    # Tạo CoAP server
    root = Site()
    sensor_resource = SensorResource(firebase_enabled)
    root.add_resource(('sensor',), sensor_resource)
    
    try:
        await Context.create_server_context(root, bind=(COAP_SERVER_IP, COAP_SERVER_PORT))
        print(f"\n CoAP server started successfully!")
        print(f"   Listening on: coap://{COAP_SERVER_IP}:{COAP_SERVER_PORT}")
        print(f"   Endpoint: /sensor")
        print(f"   Method: POST")
        print(f"   Accepts: temperature, humidity, fan")
        print(f"   Firebase: {' Enabled' if firebase_enabled else ' Disabled'}")
        print("\n Waiting for data from ESP32...")
        print("   Press Ctrl+C to stop\n")
        
        # Keep running
        await asyncio.get_running_loop().create_future()
        
    except Exception as e:
        print(f"\n Server startup failed: {e}")
        return

if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\n\n Server stopped by user")
        print(" Goodbye!\n")
    except Exception as e:
        print(f"\n Fatal error: {e}\n")