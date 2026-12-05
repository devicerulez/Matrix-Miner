# T-Display S3 Miner

Firmware per **LilyGO T-Display S3** (versione senza touch), derivato da
[Gheop/NerdMiner_v2](https://github.com/Gheop/NerdMiner_v2), a sua volta fork di
[NerdMiner v2](https://github.com/BitMaker-hub/NerdMiner_v2) (licenza MIT, vedi `LICENSE`).
Documentazione originale: `README.upstream.md`.

## Compilare con GitHub
1. Crea un repository e carica **tutto** il contenuto di questa cartella, inclusa `.github` (cartella nascosta).
2. Apri **Actions > Build firmware** e attendi il segno verde.
3. Scarica l'artifact `tdisplay-s3-firmware`.

- Prima installazione: `NerdminerV2_factory.bin` all'indirizzo `0x0`.
- Aggiornamenti: `NerdminerV2_firmware.bin` all'indirizzo `0x10000`.

Se la scheda non viene rilevata: tieni premuto BOOT, premi e rilascia Reset, poi rilascia BOOT.

## Primo avvio
Collegati alla rete `NerdMinerAP` (password `MineYourCoins`), apri `192.168.4.1` e inserisci
Wi-Fi e indirizzo Bitcoin. La schermata "Interfaccia web" mostra IP, utente e password.
La pagina usa HTTP: usala solo dalla tua rete di casa.

## Pulsanti
| Pulsante | Click | Doppio click | Pressione 3 s |
|---|---|---|---|
| BOOT | schermata successiva | ruota il display | display acceso/spento |
| IO14 | luminosità | - | configurazione Wi-Fi |

## Lingua
Italiano o inglese per la pagina web e la schermata "Interfaccia web".
Le quattro schermate grafiche originali restano in inglese (le scritte sono dentro le immagini).
Il portale Wi-Fi di primo avvio resta in inglese.

## Hashrate
L'autore del fork di partenza riporta circa 359 KH/s su questa scheda. Il valore con queste
modifiche **non è stato misurato**.
