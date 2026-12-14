# Messages in the Minnow example

The [browser](../www/js/interactions.js) and [C example](../example/src/MinnowRefPlatMain.c) exchange text messages in JavaScript Object Notation (JSON). Each message is a two-element array. The first element is a string naming the message. The second is its data.

For example, the browser sends `["setled",{"id":1,"on":true}]` to switch LED 1 on. The device reports the new state in the same format.

## Login and initial state

| Message | Sent by | Data |
| --- | --- | --- |
| `devname` | Device | An array containing one string, the device's display name. |
| `nonce` | Device | A string containing a 12-byte challenge encoded in Base64. The device sends a challenge after `devname` and another if the login fails. |
| `auth` | Browser | An object with `name` (username string) and `hash` (40 hexadecimal characters representing the 20-byte reply). |
| `ledinfo` | Device | An object with a `leds` array. Each LED has an integer `id`, a string `name`, a string `color` and a boolean `on`. This message tells the browser that login succeeded. |
| `settemp` | Device | An integer in tenths of a degree Celsius. The device sends the initial temperature and subsequent changes. |
| `setled` | Either | An object with `id` (integer from `ledinfo`) and `on` (boolean). |

### Authentication and password management

A nonce is a value the device sends for one login attempt. In this demo, the browser computes a SHA-1 hash of the password. It appends the decoded nonce to the 20 raw bytes of the hash. It then hashes those 32 bytes with SHA-1 and sends the result as hexadecimal text.

These details help you write a compatible client. For a product, use a current [password storage design](https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html).

The host example stores the SHA-1 hashes of the username and password in `CREDENTIALS.SHA1` in its working directory after a credential change. Treat that file as sensitive. The [initial demo login](../README.md#try-the-controls) applies when there are no saved credentials.

The login exchange does not encrypt the page, the commands or a password change. The change request contains the old and new passwords as strings. Use [HTTPS and secure WebSockets](HTTPS.md) with a trusted certificate and keep real credentials out of this demo.

## Requests and replies

The calculator needs a reply to a particular calculation. The example calls these messages `AJAX`. They travel over the same WebSocket as the LED and temperature events. A numeric request ID lets [connection.js](../www/js/connection.js) match each reply to its request.

| Direction | Example |
| --- | --- |
| Request | `["AJAX",["math/add",7,[2,3]]]` |
| Success | `["AJAX",[7,{"rsp":5}]]` |
| Another request | `["AJAX",["math/div",8,[2,0]]]` |
| Error | `["AJAX",[8,{"err":"Divide by zero!"}]]` |

To reproduce the second request in the browser, enter `2 ÷ 0.0`. The calculator clears a lone `0` from its input buffer, so that entry sends `null` in place of the number.

A request contains the service name (string), request ID (integer) and arguments (array). The reply contains the same ID and an object with either `rsp` (the result) or `err` (an error string).

- `math/add`, `math/subtract`, `math/mul` and `math/div` each take two numbers and return a number. Division by zero returns an error.
- `auth/setcredentials` takes four strings in order, the current username and password followed by the new username and password. Success returns the boolean `true`. On failure the caller receives an error.

## Binary uploads

The browser sends file data in chunks of up to 1,400 bytes. Each binary message starts with one extra byte that tells the device whether more data follows. The browser sends `1` for each intermediate chunk and `2` for the last one.

The device acknowledges every tenth chunk and the final chunk. For example, `["uploadack",10]` confirms receipt of the first ten chunks. The count covers the entire upload so far. The browser limits the queue to 20 unacknowledged messages at a time.

The host writes the data to `FIRMWARE.bin` in its working directory. If the final chunk arrives in several reads, the example can acknowledge it early and send an extra acknowledgment. Treat the count as a progress indicator. The demo does not verify a firmware signature or install an update.
