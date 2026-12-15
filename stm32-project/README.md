# STM32H533 – AES-256-CBC Entschlüsselung

Entschlüsselt eine mit `openssl enc -aes-256-cbc` erzeugte Datei auf dem
STM32H533 unter Nutzung der Hardware-CRYP-Peripherie (AES-Beschleuniger).

## Dateien

| Datei | Inhalt |
|---|---|
| `aes_config.h` | Schlüssel, IV und Ciphertext (auto-generiert) |
| `main.c` | Firmware: CRYP-AES-CBC-Decrypt + UART-Ausgabe (USART3, PD8/PD9, 115200 8N1) |

## Testvektor (openssl)

```bash
# Schlüssel + IV erzeugen
openssl rand -hex 32 > key.hex
openssl rand -hex 16 > iv.hex

# Verschlüsseln (PKCS#7-Padding ist Default bei openssl enc)
openssl enc -aes-256-cbc -K "$(cat key.hex)" -iv "$(cat iv.hex)" \
    -in plaintext.txt -out encrypted.bin

# Gegenprobe entschlüsseln
openssl enc -d -aes-256-cbc -K "$(cat key.hex)" -iv "$(cat iv.hex)" \
    -in encrypted.bin -out decrypted.txt
```

## Verwendeter Testschlüssel

- **Key (256 Bit):** siehe `sample/key.hex`
- **IV (128 Bit):** siehe `sample/iv.hex`
- **Ciphertext:** 144 Bytes = 9 AES-Blöcke (140 Byte Klartext + PKCS#7-Pad)

## Nutzung auf dem STM32H533

1. Projekt in STM32CubeIDE anlegen (STM32H533RE, z. B. NUCLEO-H533RE).
2. `main.c` und `aes_config.h` in `Core/Src` bzw. `Core/Inc` kopieren.
3. In CubeMX: **CRYP** aktivieren (AES-CBC, 256-bit Key) und **USART3** auf
   PD8 (TX) / PD9 (RX), 115200 Baud. CRYP-Clock in RCC einschalten.
4. Builden, flashen, seriellen Monitor (115200 8N1) öffnen.
5. Ausgabe: Ciphertext (Hex), entschlüsselter Hexdump, Klartext.

## Hinweise

- Der STM32H533-CRYP erwartet **Key und IV als 32-Bit-Worte**; bei
  `CRYP_DATATYPE_8B` werden die Bytes in Big-Endian-Worte gewandelt.
  `openssl -K/-iv` erwartet Hex-Strings in Byte-Reihenfolge – kompatibel.
- PKCS#7-Padding wird nach dem Decrypt anhand des letzten Bytes entfernt.
- Die exakten Feldnamen der `CRYP_InitTypeDef` können je nach
  STM32H5-HAL-Version leicht variieren; ggf. an die installierte HAL anpassen.
