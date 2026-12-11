#ifndef AWS_CERT_H
#define AWS_CERT_H

// Amazon Root CA 1
static const char AWS_ROOT_CA[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
AMAZON_ROOT_CA_1
-----END CERTIFICATE-----
)EOF";

// Device Certificate
static const char AWS_DEVICE_CERT[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
DEVICE_CERTIFICATEY
-----END CERTIFICATE-----
)EOF";

// Private Key
static const char AWS_PRIVATE_KEY[] PROGMEM = R"EOF(
-----BEGIN RSA PRIVATE KEY-----
PRIVATE_KEY
-----END RSA PRIVATE KEY-----
)EOF";
#endif