// Copy this file to secrets.h and fill it in. secrets.h is ignored by git.
// Never commit it and never save it in a public Wokwi project.
#pragma once

const char WIFI_SSID[] = "Wokwi-GUEST";
const char WIFI_PASSWORD[] = "";

// Must match the ThingName parameter of the CloudFormation stack
const char THING_NAME[] = "soil-node-01";

// AWS IoT console > Settings > Device data endpoint
const char AWS_IOT_ENDPOINT[] = "xxxxxxxxxxxxxx-ats.iot.us-east-1.amazonaws.com";

// https://www.amazontrust.com/repository/AmazonRootCA1.pem
const char AWS_ROOT_CA[] = R"EOF(
-----BEGIN CERTIFICATE-----
...
-----END CERTIFICATE-----
)EOF";

// xxxx-certificate.pem.crt
const char DEVICE_CERTIFICATE[] = R"EOF(
-----BEGIN CERTIFICATE-----
...
-----END CERTIFICATE-----
)EOF";

// xxxx-private.pem.key
const char DEVICE_PRIVATE_KEY[] = R"EOF(
-----BEGIN RSA PRIVATE KEY-----
...
-----END RSA PRIVATE KEY-----
)EOF";
