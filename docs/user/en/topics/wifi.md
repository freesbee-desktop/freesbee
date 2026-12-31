# Wi-Fi

## Joining a network

Open quick settings (the status icons in the top bar) and click the arrow on
the Wi-Fi tile, or open [Settings](../settings.md) → Wi-Fi. Pick a network
and type its password. The computer remembers it and joins it again by
itself.

To forget a network, so the computer stops joining it, open it in Settings →
Wi-Fi and choose **Forget**.

## Turning Wi-Fi off

Click the Wi-Fi tile in quick settings. It stays off, after a restart too,
until you turn it on again.

## When there is no Wi-Fi

If Settings says the computer has no Wi-Fi interface, FreeBSD has not set
up the wireless card yet. The FreeBSD Handbook explains how, in its chapter
on [wireless networking](https://docs.freebsd.org/en/books/handbook/network/#network-wireless).
In short, as root, with the driver name from `sysctl net.wlan.devices`:

```
sysrc wlans_rtw890="wlan0"
sysrc ifconfig_wlan0="WPA DHCP"
service netif restart
```

(`rtw890` is an example: use the name your computer shows.)

When a network cable is plugged in too, the computer uses the cable. Unplug
it and the connection moves to Wi-Fi within a few seconds; plug it back and
it returns to the cable once the cable has an address again.
