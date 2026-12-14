# Check the SharkSSL build

Start the [HTTPS example](../README.md#build-with-sharkssl) and leave it running. Transport Layer Security (TLS) encrypts the traffic. The certificate lets a client check which server answered.

## Test the bundled page with curl

The example uses a certificate for `device`. Most browsers do not trust its issuer. On Linux, you can tell curl to trust that certificate for a single request. You need OpenSSL, `xxd` and a curl build that uses OpenSSL.

Open a second terminal in the directory containing `SharkSSL` and `MinnowServer`. Set `port` to the number Minnow printed. Close any browser tab that already has a WebSocket open to this example, which handles one connection at a time.

```sh
# Read the public certificate from the start of the example's C array.
grep -oE '0x[[:xdigit:]]{2}' SharkSSL/examples/certificates/device_RSA_2048.h |
  cut -c3- | xxd -r -p | openssl x509 -inform DER -out demo-cert.pem

# Resolve "device" locally for this request and check the certificate by name.
port=9443
curl --noproxy '*' --resolve "device:$port:127.0.0.1" --cacert demo-cert.pem \
  --compressed --fail --silent --show-error --output /dev/null \
  --write-out 'HTTP %{http_code}\n' "https://device:$port/"
```

`HTTP 200` means curl accepted the example certificate and fetched the page over HTTPS. Using `localhost` in place of `device` changes the name curl checks and should fail. This test leaves your operating system and browser trust settings alone.

## Use your own certificate in a browser

Choose the name you will enter in the browser. Get a certificate for that name from an authority your browser trusts. Your organization may already issue certificates for development machines. Keep the private key and any header that contains it out of source control.

1. Convert the certificate chain and matching private key with [SharkSSLParseCert](https://realtimelogic.com/ba/doc/en/C/shark/certmanagement.html#CertificateTools). On Linux, build the tool with `make -C SharkSSL/build SharkSSLParseCert` from the parent directory. Store the generated C header in a private directory on your compiler's include path.
2. In [MinnowRefPlatMain.c](../example/src/MinnowRefPlatMain.c), replace the include for `certificates/device_RSA_2048.h` with your private header. In `SharkSsl_addCertificate`, replace `sharkSSL_RTL_device` with the array name from that header.
3. Rebuild with SharkSSL. Open the HTTPS address using the name on your certificate and the port the server prints. Check that your browser accepts the certificate without a warning.
4. In the browser's developer tools, open **Network**, select **WS** and reload. The WebSocket address should start with `wss://`. Select the connection and look for the `devname` and `nonce` messages.

Anyone can download the demo certificate and private key. For a product, give each device its own identity and plan for [certificate renewal](https://realtimelogic.com/articles/Certificate-Management-for-Embedded-Systems).

## Use an existing SharkSSL project

If you already have a SharkSSL project, add the reference application as a separate executable. Both repositories include the Minnow server code. Use one copy of `MSLib.c` and its matching header. The socket library you link selects plain or encrypted connections.

1. Add [MinnowRefPlatMain.c](../example/src/MinnowRefPlatMain.c), [JsonStaticAlloc.c](../example/src/JsonStaticAlloc.c), its [header](../example/src/JsonStaticAlloc.h) and [index.c](../example/src/index.c). The host program supplies its own `main`.
2. Include SharkSSL's `inc`, `examples` and platform directories. Use `src/MinnowServer/MSLib.c` with `inc/MSLib.h` from SharkSSL. Keep `src/WsHandshake.ch` in place. Omit the copy in `MinnowServer/src`.
3. Use SharkSSL's `SharkSSL.c`, `selib.c` and `SharkMQ.c` as in the [example Makefile](../example/make/Makefile). Build with `SHARKSSL_USE_SHA1=1` for the WebSocket opening handshake and the demo login. Use the same configuration for the library and application.
4. Add the files listed under `JSON_SOURCE` in that Makefile. For those files, put `JSON/inc` first so the compiler finds the JSON configuration and formatting headers. For the application, follow the Makefile's include order. Omit `../../src` if you use SharkSSL's copy of Minnow.

The two socket libraries use the same filenames. For HTTPS, pair [SharkSSL/inc/selib.h](https://github.com/RealTimeLogic/SharkSSL/blob/main/inc/selib.h) with `SharkSSL/src/selib.c`. That header defines `MS_SEC`, which selects the TLS setup in the example. The files in [SMQ/C/src](https://github.com/RealTimeLogic/SMQ/tree/master/C/src) implement plain sockets. Keep just the selected pair on your build's search paths. Let the header define `MS_SEC`.
