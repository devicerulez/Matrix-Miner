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
Wi-Fi e indirizzo Bitcoin. L'indirizzo IP della pagina web è scritto sulla schermata Miner (riga WEB). Non serve utente né password: la pagina è aperta a chiunque sia nella tua rete locale.
La pagina usa HTTP: usala solo dalla tua rete di casa.

## Pulsanti
| Pulsante | Click | Doppio click | Pressione 3 s |
|---|---|---|---|
| BOOT | schermata successiva | ruota il display | display acceso/spento |
| IO14 | luminosità | - | configurazione Wi-Fi |

## Versione
V2.2.1. Compare all'avvio, sulla schermata Miner (in basso a destra, sulla riga UPTIME) e sulla pagina web.

## Schermate
Nella schermata Miner il contatore BLOCKS è in un riquadro accanto all'hashrate: a 0 è verde scuro, quando trovi un blocco diventa oro e lampeggia. Due schermate di solo testo, in stile matrix: Miner (con hashrate, statistiche e indirizzo IP della pagina web) e Clock (ora, data, prezzo del Bitcoin, altezza del blocco).
Prezzo, altezza del blocco e dati di rete vengono scaricati in un processo separato, quindi il cambio
schermata non aspetta la rete.

## Pagina web
Il pulsante **Aggiorna** applica subito, senza riavviare: lingua (italiano/inglese), luminosità,
spegnimento automatico del display (mai, da 1 minuto a 1 ora), fuso orario, pool, porta, password del
pool e indirizzo Bitcoin (il miner si riconnette al pool da solo). Un tasto fisico riaccende il display;
quella pressione serve solo a riaccenderlo.
Il portale Wi-Fi di primo avvio resta in inglese.

## Hashrate
L'autore del fork di partenza riporta circa 359 KH/s su questa scheda. Il valore con queste
modifiche **non è stato misurato**.
