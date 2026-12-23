import json
import paho.mqtt.client as mqtt

MQTT_BROKER = "localhost"
MQTT_PORT = 1884
MQTT_TOPIC = "radar/data"

latest_data = {
    "distance": None,
    "speed": None,
    "range": None
}


def on_connect(client, userdata, flags, reason_code, properties):
    if reason_code == 0:
        print("MQTT Connected!")
        client.subscribe(MQTT_TOPIC)
    else:
        print("Connection Failed:", reason_code)


def on_message(client, userdata, msg):
    global latest_data

    try:
        latest_data = json.loads(msg.payload.decode())
        print(latest_data)
    except (ValueError, UnicodeError):
        print("Invalid JSON data")


client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)

client.on_connect = on_connect
client.on_message = on_message


def start_mqtt():
    client.connect_async(MQTT_BROKER, MQTT_PORT, 60)
    client.loop_start()


def stop_mqtt():
    client.disconnect()
    client.loop_stop()


def get_radar_data():
    return latest_data