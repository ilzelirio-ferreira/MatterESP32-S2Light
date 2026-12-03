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
