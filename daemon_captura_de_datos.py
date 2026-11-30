import paho.mqtt.client as mqtt
import pymysql
import json
import time

def obtener_conexion():
    return pymysql.connect(
        host="localhost",
        user="arduino",
        password="jar2412",
        database="Monitoreo_Sensor",
        autocommit=True
    )

def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print("--> Conectado al broker MQTT.", flush=True)
        client.subscribe("sensor/7_1/datos")
        print("--> Suscrito exitosamente a sensor/7_1/datos", flush=True)
    else:
        print(f"!!! Error al conectar a MQTT. Codigo de retorno: {rc}", flush=True)

def on_message(client, userdata, msg):
    try:
        datos = json.loads(msg.payload.decode('utf-8'))
        sql = """INSERT INTO Sens_7_1
                (humedad, temperatura, ec, ph, nitrogeno, fosforo, potasio)
                VALUES (%s, %s, %s, %s, %s, %s, %s)"""
        valores = (
            datos['hum'], datos['temp'], datos['ec'],
            datos['ph'], datos['n'], datos['p'], datos['k']
        )

        db = obtener_conexion()
        with db.cursor() as cursor:
            cursor.execute(sql, valores)
        db.close()

        print(f"Registro exitoso: Temp={datos['temp']}C, Hum={datos['hum']}%", flush=True)

    except Exception as e:
        print(f"!!! Error al procesar/insertar en MariaDB: {e}", flush=True)

# Configurar callbacks de MQTT
client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION1)
client.on_connect = on_connect
client.on_message = on_message

# Bucle de reintentos iniciales para arranque autonomo sin PC
while True:
    try:
        client.connect("localhost", 1883, 60)
        client.loop_forever() # Maneja reconexiones automaticas invocando on_connect
    except Exception as e:
        print(f"Broker/Red aun no listos ({e}). Reintentando en 5 segundos...", flush=True)
        time.sleep(5)
