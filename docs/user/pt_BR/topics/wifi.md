# Wi-Fi

## Entrar numa rede

Abra as configurações rápidas (os ícones de status na barra superior) e
clique na seta do botão Wi-Fi, ou abra [Configurações](../settings.md) →
Wi-Fi. Escolha uma rede e digite a senha. O computador se lembra dela e volta
a entrar sozinho.

Para esquecer uma rede, e o computador parar de entrar nela, abra a rede em
Configurações → Wi-Fi e escolha **Esquecer**.

## Desligar o Wi-Fi

Clique no botão Wi-Fi nas configurações rápidas. Ele continua desligado,
mesmo depois de reiniciar, até você ligá-lo de novo.

## Quando não há Wi-Fi

Se as Configurações disserem que o computador não tem interface Wi-Fi, o
FreeBSD ainda não configurou a placa de rede sem fio. O Handbook do FreeBSD
explica como, no capítulo sobre
[redes sem fio](https://docs.freebsd.org/en/books/handbook/network/#network-wireless).
Em resumo, como root, com o nome do driver que aparece em
`sysctl net.wlan.devices`:

```
sysrc wlans_rtw890="wlan0"
sysrc ifconfig_wlan0="WPA DHCP"
service netif restart
```

(`rtw890` é um exemplo: use o nome que o seu computador mostrar.)

Quando um cabo de rede também está ligado, o computador usa o cabo. Ao
desligá-lo, a conexão passa para o Wi-Fi em alguns segundos; ao ligá-lo de
novo, ela volta para o cabo assim que ele tiver um endereço de novo.
