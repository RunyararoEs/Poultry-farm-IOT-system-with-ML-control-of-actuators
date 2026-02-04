#!/usr/bin/env python3

#Topics: poultry/device{N}/temperature
#poultry/device{N}/light
# poultry/device{N}/humidity
 # poultry/device{N}/water
# poultry/device{N}/chickens
# poultry/device{N}/gate


import paho.mqtt.client as mqtt
import requests
from datetime import datetime
import time
import sys

#configuration
MQTT_BROKER = "10.35.122.191"
MQTT_PORT = 1883
MQTT_TOPICS = [
    "poultry/+/temperature",
    "poultry/+/light",
    "poultry/+/humidity",
    "poultry/+/water",
    "poultry/+/chickens",
    "poultry/+/gate"
]

PHP_ENDPOINT = "http://10.35.122.191/finalproj/insert.php"
OWNER_NAME = "dianamurungu"

#sensor Type IDs
SENSOR_TYPES = {
    'temperature': '3',
    'light': '1',
    'humidity': '2',
    'water': '4',        #Water level sensor
    'chickens': '5',     #chicken counter
    'gate': '6'          #Gate status
}


stats = {
    'total': 0,
    'success': 0,
    'failed': 0,
    'start_time': time.time()
}

def on_connect(client, userdata, flags, rc):
    """called when connected to MQTT broker"""
    if rc == 0:
        print("="*60)
        print("CONNECTED TO MQTT BROKER")
        print(f"  Server: {MQTT_BROKER}:{MQTT_PORT}")
        print("="*60)
        
        #subscribe to all topics
        for topic in MQTT_TOPICS:
            client.subscribe(topic)
            print(f"  Subscribed: {topic}")
        
        print("="*60)
        print("Waiting for sensor data...\n")
    else:
        print(f"Connection failed with code {rc}")
        sys.exit(1)

def on_disconnect(client, userdata, rc):
    """called when disconnected from broker"""
    if rc != 0:
        print(f"\nUnexpected disconnect (rc={rc})")
        print("Attempting to reconnect...")

def on_message(client, userdata, msg):
    """called when a message is received"""
    try:
        #parse topic: poultry/device1/temperature
        topic = msg.topic
        payload = msg.payload.decode().strip()
        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        
        #Extract device ID and sensor type
        parts = topic.split('/')
        if len(parts) != 3:
            print(f"Invalid topic format: {topic}")
            return
        
        device_id = parts[1].replace('device', '')
        sensor_type = parts[2]
        
        #Build owner identifier
        owner = f"{OWNER_NAME}_device{device_id}"
        
        #Get sensor type ID
        sensor_type_id = SENSOR_TYPES.get(sensor_type)
        if not sensor_type_id:
            print(f"Unknown sensor type: {sensor_type}")
            return
        
        #print received data with special formatting for Node 3
        if sensor_type in ['water', 'chickens', 'gate']:
            status = ""
            if sensor_type == 'gate':
                status = " (OPEN)" if payload == "1" else " (CLOSED)"
            print(f"[{timestamp}] Device {device_id} | {sensor_type:12} = {payload:8}{status}")
        else:
            print(f"[{timestamp}] Device {device_id} | {sensor_type:12} = {payload:8}")
        
        #send to database
        send_to_database(owner, sensor_type_id, payload)
        
    except Exception as e:
        print(f"Error processing message: {e}")
        stats['failed'] += 1

def send_to_database(owner, sensor_type_id, value):
    """send data to database via PHP script"""
    try:
        params = {
            'SOwner': owner,
            'SensorTypeID': sensor_type_id,
            'SensorReading': value
        }
        
        response = requests.get(PHP_ENDPOINT, params=params, timeout=10)
        stats['total'] += 1
        
        if response.status_code == 200:
            stats['success'] += 1
            print(f"SUCCESS: Database insert successful")
        else:
            stats['failed'] += 1
            print(f"ERROR: Database error (HTTP {response.status_code})")
            print(f"Response: {response.text[:100]}")
        
        #print statistics every 20 messages
        if stats['total'] % 20 == 0:
            print_statistics()
            
    except requests.exceptions.Timeout:
        stats['failed'] += 1
        print(f"  ERROR: Database request timeout")
    except requests.exceptions.RequestException as e:
        stats['failed'] += 1
        print(f"  ERROR: Database request error: {e}")
    except Exception as e:
        stats['failed'] += 1
        print(f"  ERROR: Unexpected error: {e}")

def print_statistics():
    """print cumulative statistics"""
    runtime = time.time() - stats['start_time']
    runtime_str = time.strftime("%H:%M:%S", time.gmtime(runtime))
    success_rate = (stats['success'] / stats['total'] * 100) if stats['total'] > 0 else 0
    
    print("\n" + "="*60)
    print("STATISTICS")
    print("-"*60)
    print(f"  Total messages:    {stats['total']}")
    print(f"  Successful:        {stats['success']}")
    print(f"  Failed:            {stats['failed']}")
    print(f"  Success rate:      {success_rate:.1f}%")
    print(f"  Runtime:           {runtime_str}")
    print("="*60 + "\n")

def main():
    print("\n" + "="*60)
    print("pOULTRY FARM MQTT TO DATABASE BRIDGE")
    print("="*60)
    print(f"MQTT Broker:  {MQTT_BROKER}:{MQTT_PORT}")
    print(f"pHP Endpoint: {PHP_ENDPOINT}")
    print(f"Owner Name:   {OWNER_NAME}")
    print("="*60 + "\n")
    
    #create MQTT client
    client = mqtt.Client(client_id="poultryMQTTBridge")
    client.on_connect = on_connect
    client.on_disconnect = on_disconnect
    client.on_message = on_message
    
    try:
        #connect to broker
        print("connecting to MQTT broker...")
        client.connect(MQTT_BROKER, MQTT_PORT, 60)
        
        #start loop (blocking)
        client.loop_forever()
        
    except KeyboardInterrupt:
        print("\n\n" + "="*60)
        print("SHUTTING DOWN")
        print_statistics()
        client.disconnect()
        print("Disconnected from MQTT broker")
        print("="*60 + "\n")
        
    except ConnectionRefusedError:
        print(f"\nCannot connect to MQTT broker at {MQTT_BROKER}:{MQTT_PORT}")
        print("check that the broker is running and the IP is correct")
        sys.exit(1)
        
    except Exception as e:
        print(f"\nFatal error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()