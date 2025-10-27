#!/usr/bin/env python3
"""
Test CoAP Client - Gửi dữ liệu giả lập đến server
"""

import asyncio
import json
from aiocoap import *

SERVER_IP = "192.168.100.162"
SERVER_PORT = 5683

async def send_test_data():
    """Gửi dữ liệu test đến CoAP server"""
    
    # Tạo context
    protocol = await Context.create_client_context()
    
    # Tạo payload
    data = {
        "temperature": 25.5,
        "humidity": 60.0
    }
    payload = json.dumps(data).encode('utf-8')
    
    # Tạo request
    request = Message(code=POST, payload=payload)
    request.opt.uri_host = SERVER_IP
    request.opt.uri_port = SERVER_PORT
    request.opt.uri_path = ("sensor",)
    request.opt.content_format = 50  # application/json
    
    print(f"📤 Sending test data to coap://{SERVER_IP}:{SERVER_PORT}/sensor")
    print(f"   Payload: {data}")
    
    try:
        response = await protocol.request(request).response
        print(f"✅ Response received:")
        print(f"   Code: {response.code}")
        print(f"   Payload: {response.payload.decode()}")
    except Exception as e:
        print(f"❌ Error: {e}")

if __name__ == "__main__":
    asyncio.run(send_test_data())