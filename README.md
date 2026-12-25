[![Cover: a low-poly model of the project](docs/cover.jpg)](https://main.dvp96gnnlun1.amplifyapp.com/projects/soil-telemetry-node.html)

# Soil Telemetry Node

An ESP32 node that measures soil moisture, air temperature and air humidity, and sends the readings over **MQTT** to **AWS IoT Core**, which stores them in **DynamoDB**. It runs in the [Wokwi](https://wokwi.com) simulator, so no hardware is needed.

**[The story of this project, with pictures](https://main.dvp96gnnlun1.amplifyapp.com/projects/soil-telemetry-node.html)**

> **Español:** un nodo ESP32 que mide la humedad del suelo y la temperatura y humedad del aire, y envía los datos por MQTT a AWS IoT Core, que los guarda en DynamoDB. Corre en el simulador Wokwi, sin comprar nada. Está en desarrollo: los sensores son simulados y falta probarlo con una cuenta real de AWS. [La historia del proyecto, con imágenes](https://main.dvp96gnnlun1.amplifyapp.com/proyectos/nodo-de-suelo.html).
>
> **Português:** um nó ESP32 que mede a umidade do solo e a temperatura e umidade do ar, e envia os dados por MQTT para o AWS IoT Core, que os guarda no DynamoDB. Roda no simulador Wokwi, sem comprar nada. Está em desenvolvimento: os sensores são simulados e falta testá-lo com uma conta real da AWS. [A história do projeto, com imagens](https://main.dvp96gnnlun1.amplifyapp.com/projetos/no-de-solo.html).

> **Status:** in development. The firmware compiles and the AWS template passes linting on every push. The sensors are simulated; there is no physical node yet. Demo mode has been run in Wokwi ([open the simulation](https://wokwi.com/projects/483531170753228801)). AWS mode has not been tested against a real AWS account yet.

## Architecture

```mermaid
flowchart LR
    subgraph node["ESP32 node (Wokwi)"]
        soil["Soil moisture<br/>(potentiometer)"] --> esp["ESP32"]
        dht["DHT22<br/>temperature, humidity"] --> esp
    end
    esp -- "MQTT over TLS<br/>soil/&lt;device&gt;/telemetry" --> iot["AWS IoT Core"]
    iot --> rule["IoT rule<br/>adds device ID and time"]
    rule --> db[("DynamoDB")]
    rule -. errors .-> logs["CloudWatch Logs"]
```

Each reading looks like this:

```json
{
  "soil_raw": 2048,
  "soil_moisture_pct": 52.9,
  "air_temperature_c": 24.0,
  "air_humidity_pct": 65.0,
  "uptime_s": 31
}
```

## Design decisions

- **Least privilege:** the IoT policy lets each device connect only under its own name and publish only to its own topic.
- **Device ID from the topic:** the rule takes it from the MQTT topic, not from the payload, so a device cannot write data as another one.
- **No server code:** an IoT rule writes straight to DynamoDB, without a Lambda function to maintain.
- **Bounded storage:** readings expire after 30 days through DynamoDB TTL.
- **Failed sensor, partial data:** if the DHT22 does not respond, the soil reading is still sent.

## Try it without AWS

Demo mode publishes to a public test broker, with no account or keys.

1. Open a [new ESP32 project in Wokwi](https://wokwi.com/projects/new/esp32).
2. Copy the files from `firmware/soil_node/`:
   - `soil_node.ino` → `sketch.ino`
   - `diagram.json` → `diagram.json`
   - `libraries.txt` → a new file with the same name
3. Start the simulation. The serial monitor shows the topic and one reading every 30 seconds.
4. Turn the potentiometer to change the soil moisture, or click the DHT22 to change the air values.

To see the messages arrive, subscribe to the printed topic with any MQTT client connected to `broker.hivemq.com`.

## Connect it to AWS

> **Keep your keys private.** Projects saved in Wokwi can be public. Run the AWS mode without saving the project, or remove `secrets.h` first.

1. **Create the stack.** In the CloudFormation console, create a stack from `aws/template.yaml`. With the AWS CLI:

   ```bash
   aws cloudformation deploy --template-file aws/template.yaml \
     --stack-name soil-telemetry --capabilities CAPABILITY_IAM
   ```

2. **Create the certificate.** In AWS IoT Core, go to **Security → Certificates** and create one with auto-generated keys. Download the certificate and the private key, and activate it. Attach the policy and the thing listed in the stack outputs.
3. **Fill in the secrets.** Copy `secrets.example.h` to `secrets.h`, complete it, and add it to the Wokwi project. The firmware switches to AWS mode when that file exists.
4. **Check the data.** Run the simulation and open the table in DynamoDB under **Explore items**.

When you finish, deactivate and delete the certificate, then delete the stack. That removes the table and its data.

## Moving to real hardware

Replace the potentiometer with a capacitive soil moisture sensor on GPIO 34, set your WiFi credentials, and measure `SOIL_RAW_DRY` (sensor in air) and `SOIL_RAW_WET` (sensor in water) again.

## Tech stack

ESP32 · Arduino C++ · MQTT · AWS IoT Core · DynamoDB · CloudFormation · GitHub Actions
