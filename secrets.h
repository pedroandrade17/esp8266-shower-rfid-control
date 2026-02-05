// Replace these certificates with your own TLS certificates for MQTT broker
// Generate certificates for your Home Assistant MQTT broker and paste them here

const char CLIENT_CERT[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
YOUR_CLIENT_CERTIFICATE_HERE
-----END CERTIFICATE-----
)EOF";

const char CLIENT_PRIVATE_KEY[] PROGMEM = R"EOF(
-----BEGIN RSA PRIVATE KEY-----
YOUR_CLIENT_PRIVATE_KEY_HERE
-----END RSA PRIVATE KEY-----
)EOF";

const char MQTT_BROKER_CERT[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
YOUR_MQTT_BROKER_CERTIFICATE_HERE
-----END CERTIFICATE-----
)EOF";

const char CA_CERT[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
YOUR_CA_CERTIFICATE_HERE
-----END CERTIFICATE-----
)EOF";


