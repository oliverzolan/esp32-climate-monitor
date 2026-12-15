# Shelly humidifier control

The ESP32 controls switch 0 of a Shelly Plug US Gen4 over its local HTTP RPC API.
No computer or Matter controller is required during operation.

Copy `main/shelly_config.example.h` to `main/shelly_config.h` if the local file is missing.
Set `SHELLY_URL` to the plug origin, such as `http://192.168.4.90`, without a trailing slash.
Reserve that address in your router.
Set `SHELLY_PASSWORD` if local authentication is enabled; the username is admin.
The local configuration is Git-ignored.
An empty URL disables control.

The default example thresholds turn ON below 45 percent RH and OFF at 50 percent RH.
These are separate from the LED thresholds and can be changed in the local header.
The worker first requests and confirms OFF before allowing automatic ON.
Failed or invalid readings and readings older than 10 seconds request OFF.
HTTP calls run in a separate FreeRTOS task with two-second request timeouts.
The worker checks the plug output after commands and reports unknown or unconfirmed states as failures.
Plug output confirmation does not prove mist is being produced.

ON requests include a 30-second flip-back timer, renewed about every 10 seconds.
This bounds an ON period if controller communication stops after a successful timed request.
Verify timer renewal and expiry on the actual plug before relying on it.
Configure the plug's power-on state to OFF and disable conflicting schedules and automations.
A network failure prevents guaranteed delivery of an immediate OFF request.

Use a humidifier confirmed to resume operation after power is restored.
The previous touch-controlled humidifier can only support automatic shutoff.
Retain the appliance's empty-tank protection.

Build and flash after setting the address.
First test with a lamp, including thresholds, sensor disconnection, Wi-Fi loss, ESP32 power loss, and plug restart.
Confirm reported output and physical output agree, including timed OFF after communication stops.
Then test the humidifier while attended.
Implementation and build checks are separate from physical verification; no plug operation has been verified yet.

Run the host policy tests from the project root:

```sh
/usr/bin/clang -std=c11 -Wall -Wextra -I main tests/test_humidifier.c main/humidifier_policy.c -o /tmp/test_humidifier && /tmp/test_humidifier
```
