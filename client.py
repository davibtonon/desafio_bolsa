import json
import random
import time

import paho.mqtt.client as mqtt

client = mqtt.Client()


client.connect("localhost", 1883)

while True:
    print("Enviando mensagem: ")
    playload = {
        "device_id": "esp32-001",
        "timestamp": time.time(),
        "temperature": random.randint(0, 100),
        "humidity": random.random(),
        "battery": random.random(),
    }

    client.publish(
        "lab/sensor",
        json.dumps(playload)
    )

    print(playload)
    time.sleep(5)
