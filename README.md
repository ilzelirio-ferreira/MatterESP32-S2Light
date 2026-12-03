# MatterESP32-S2Light

Firmware ESP-Matter para ESP32-S2 com um canal liga/desliga. A base é o [Light1Canal](https://github.com/ilzelirio-ferreira/Light1Canal/tree/86cb112948af4c1a23106dc287382edebe22de23/light). A saída ativa em nível alto está no GPIO 35 e a entrada isolada de 60 Hz está no GPIO 33. A configuração herdada usa 4 MB de flash e 2 MB de PSRAM.

## Instalação e configuração

1. Na aba **Actions**, abra uma compilação concluída e baixe o artefato `light-firmware`. Para a primeira gravação por USB, use as imagens e os endereços de `flash_args`. Nas atualizações pelo portal, use o arquivo `light.bin` das **Releases**.
2. Na primeira inicialização, conecte o celular à rede `Light-XXXXXX` aberta pela placa. A senha inicial é `configurar123`. Se o portal não aparecer automaticamente, abra `http://192.168.4.1/` e entre com a mesma senha.
3. Informe a rede Wi‑Fi de 2,4 GHz, salve e aguarde o reinício. É possível trocar a senha do portal na mesma tela. Se a placa não conseguir conectar à rede salva, o ponto de acesso reaparece depois de cerca de 30 segundos.
4. Reconecte o celular à rede local. Consulte o IP da placa na lista de clientes do roteador e abra esse endereço no navegador. Entre no portal, clique em **Abrir pareamento Matter** e use o QR code ou código manual em um controlador que aceite pareamento Matter pela rede local. A descoberta requer conectividade IPv6 e mDNS entre o dispositivo e o controlador.

## Alexa

O ponto de acesso configura o Wi‑Fi da placa. A Amazon documenta o envio direto de credenciais pela Alexa via Bluetooth LE, recurso ausente no ESP32-S2. O pareamento direto pela rede depende do controlador e ainda precisa ser validado com o Echo. Se o pareamento direto não funcionar, use um controlador que aceite Matter pela rede e, se ele oferecer compartilhamento Matter, gere um novo código para adicionar a Alexa como outra administradora. [Comissionamento Matter da Alexa](https://developer.amazon.com/en-US/docs/alexa/smarthome/matter-support.html)

## Compilação

O workflow compila em Linux com o contêiner ESP-Matter da Espressif. Em um ambiente compatível com ESP-IDF e ESP-Matter já configurados, execute a partir de `light/`:

```sh
python3 tools/fix_chip_usb_cdc.py
python3 tools/fix_idf_usb_cdc.py
idf.py set-target esp32s2
idf.py build
```

## Experimento Matter SoftAP

Esta branch inicia o comissionamento pelo AP aberto `MATTER-DDD-VVVV-PPPP`
em uma placa sem Wi-Fi salvo e sem fabric Matter. A senha de casa deve
chegar na sessão Matter via Network Commissioning. O painel web não inicia.

1. Baixe `light-firmware` da execução desta branch em **Actions** e use
   `flash_args` para gravar por USB. Use uma placa de teste sem configuração
   anterior. Apagar a flash de uma placa já configurada remove suas redes e
   pareamentos.
2. Abra o console USB a 115200 antes de reiniciar. Anote o SSID, o PIN de
   oito dígitos, o discriminador e o QR indicado em `SetupQRCode`.
3. No fluxo de referência, conecte o computador ao AP da placa e execute
   o comando abaixo. Use um computador com dois caminhos de rede
   (por exemplo, Ethernet na LAN do roteador e Wi-Fi ligado ao SoftAP) para
   que o controlador encontre o dispositivo depois que ele entrar na LAN.
   Consulte `chip-tool pairing softap` para conferir os argumentos da versão
   instalada. O endereço IPv4 abaixo é para o teste direto por IP.
4. Para testar a Alexa, comece novamente com uma placa sem rede salva e sem
   fabric. Com o Echo na rede doméstica, escaneie o QR SoftAP no app Alexa
   e observe o console USB. `Client joined Matter SoftAP` indica associação
   ao AP. `Commissioning session started` indica que o controlador abriu
   uma sessão Matter. `Station associated with operational Wi-Fi` indica
   associação da placa à rede enviada. `Commissioning complete` confirma
   o pareamento e encerra o AP. Evite publicar o QR ou o PIN em logs.

~~~sh
chip-tool pairing softap 1234 "SSID_2_4_GHZ" "SENHA" PIN DISCRIMINADOR 192.168.226.1 5540
~~~

O suporte da Alexa a esse fluxo é a hipótese do teste. O fluxo publicado
pela Amazon usa Bluetooth LE. [Especificação do SoftAP Matter, seção 5.4.2.6](https://csa-iot.org/wp-content/uploads/2023/05/22-27349-002_matter-1-1-core-specification.pdf#page=255)
