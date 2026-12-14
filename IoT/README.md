# Try the optional IoT bridge on one computer

What if the browser cannot reach your device directly? Both can connect to a broker, a program that forwards messages between them.

This example runs a Simple Message Queue (SMQ) broker in [Mako Server](https://makoserver.net/download/overview/). The device opens its own connection. You can leave inbound connections to the device closed.

![Direct access and access through the broker](../doc/img/local-and-remote-conn.jpg)

This Linux exercise uses two ports on the same computer. Both connections carry unencrypted data and stay on the local machine. In a deployment, HTTPS between the browser and broker protects only that connection. The device needs its own verified TLS connection to the broker. For background, see [how to choose between IoT and an embedded web server](https://realtimelogic.com/articles/Device-Management-via-IoT-or-Embedded-Web-Server).

## Start the broker

Install Mako Server with `mako` on your path and `mako.zip` beside the executable. Get the [HTTP demo repositories](../README.md#run-the-local-demo) and stop any running Minnow example. Start in the parent directory of `MinnowServer`, `JSON` and `SMQ`. Use a new directory for the broker so your original browser files stay intact.

```sh
# Copy the broker application, including its hidden .preload startup script.
mkdir minnow-bridge
cp -R MinnowServer/IoT/www minnow-bridge/
cp -R MinnowServer/www/. minnow-bridge/www/
cd minnow-bridge

# Leave index.lsp as the device list and give the controls their own name.
mv www/index.html www/device.htmls
sed -i '/src="js\/connection.js"/i<script src="/rtl/smq.js"></script>' www/device.htmls

# Listen on this computer only. Leave HTTPS disabled for this local exercise.
printf '%s\n' 'host="127.0.0.1"' 'port=8081' 'sslport=0' > mako.conf
mako -c mako.conf -l::www
```

Make sure Mako reports port 8081. Open [the device list](http://127.0.0.1:8081/) and look for **No Devices Connected**. The added script tells [connection.js](../www/js/connection.js) to use SMQ. [index.lsp](www/index.lsp) displays the list and opens `device.htmls` when you select a device.

## Connect the simulated device

In another terminal, start from the same parent directory. `USE_SMQ` enables the broker client and `SMQ_DOMAIN` points it at your local Mako process. The separate object directory keeps the settings out of the ordinary HTTP build.

```sh
# Use the local broker for this build. Leave the public demo option IOT unset.
make -C MinnowServer/example/make minnow AUTO_PACKWWW=0 USE_SHARKSSL=0 \
  ODIR=obj/http-local-broker \
  XCFLAGS='-DSELIB_BIND_LOOPBACK=1 -DUSE_SMQ -DSMQ_DOMAIN=\"localhost:8081\"'
./MinnowServer/example/make/minnow
```

Leave the direct Minnow page closed. After about three seconds of inactivity the device connects to the broker through [minnow-smq.lsp](www/minnow-smq.lsp). Refresh the device list, select the simulated device and [try the controls](../README.md#try-the-controls). A direct connection to Minnow takes priority and disconnects the bridge.

The [broker application](www/.preload) connects one browser to a device at a time. Keep this demo local. For a hosted service, plan access controls and certificate checks on both connections. See [how to host an SMQ broker](https://makoserver.net/articles/Setting-up-a-Low-Cost-SMQ-IoT-Broker).
