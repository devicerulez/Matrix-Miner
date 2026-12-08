# Matrix Miner (Italian and English Versions)

Firmware for the **LilyGO T-Display S3** (non-touch version), derived from
[Gheop/NerdMiner_v2](https://github.com/Gheop/NerdMiner_v2), itself a fork of
[NerdMiner v2](https://github.com/BitMaker-hub/NerdMiner_v2) (MIT license; see `LICENSE`).
Original documentation: `README.upstream.md`.

- Initial installation: `Matrix_Miner_221_factory.bin` at address `0x0`.
- Updates: `Matrix_Miner_221_firmware.bin` at address `0x10000`.

If the board is not detected: hold down BOOT, press and release Reset, then release BOOT.

## First Startup
Connect to the `NerdMinerAP` network (password: `MineYourCoins`), open `192.168.4.1`, and enter
your Wi-Fi credentials and Bitcoin address. The IP address of the web page is shown on the Miner screen (WEB line). No username or password is required: the page is accessible to anyone on your local network.
The page uses HTTP: use it only on your home network.

## Buttons
| Button | Single Click | Double Click | Hold for 3 s |
|---|---|---|---|
| BOOT | next screen | rotate display | turn display on/off |
| IO14 | brightness | - | Wi-Fi configuration |

## Version
V2.2.1. Displayed at startup, on the Miner screen (bottom right, on the UPTIME line), and on the web page.

## Screens
On the Miner screen, the BLOCKS counter appears in a box next to the hashrate: at 0 it is dark green; when you find a block, it turns gold and flashes. There are two text-only screens in Matrix style: Miner (showing hashrate, statistics, and the web page's IP address) and Clock (time, date, Bitcoin price, and block height).
The price and block height are downloaded in a separate process, so switching screens does not wait for the network.

## Web Page
The **Update** button applies the changes immediately, without restarting: language (Italian/English), brightness,
automatic display shutoff (never, or from 1 minute to 1 hour), time zone, pool, port, pool password,
and Bitcoin address (the miner reconnects to the pool automatically). A physical button turns the display back on;
that button press is used only to turn it back on.
The initial Wi-Fi setup portal remains in English.

## Hashrate
About 360-370 KH/s on this board.

## Screenshots
<p align="center"><img src="images/Matrix_Miner_1M.PNG" alt="Matrix Miner Main" width="480"></p>
<p align="center"><img src="images/Matrix_Miner_2C.PNG" alt="Matrix Miner Clock" width="480"></p>
