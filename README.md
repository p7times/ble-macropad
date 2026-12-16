# BLE Macropad: controler în timp real pe RTOS

Macropad wireless cu 16 butoane, bazat pe un microcontroler ARM cu Bluetooth Low Energy. Apăsările sunt citite în timp real și trimise laptopului ca tastatură BLE (HID over GATT), pentru a executa comenzi pe laptop (de exemplu schimbarea scenelor în OBS).

Proiect pentru disciplina *Sisteme Distribuite și de Timp Real*.

## Funcționalități țintă

- Matrice 4x4 de butoane, scanată de un timer hardware la 1 ms, cu debounce
- Trimitere taste prin BLE (HID over GATT), fără drivere sau software pe laptop
- Feedback local pe LED-uri: tasta apăsată, starea conexiunii BLE, nivelul bateriei
- Alimentare de la acumulator Li-Po, încărcare prin USB-A
- PCB propriu, proiectat în KiCad

## Arhitectură

| Componentă | Alegere |
|---|---|
| Microcontroler | STM32WB55RG (Nucleo-WB55RG pentru prototip) |
| RTOS | FreeRTOS (prin CMSIS-RTOS v2) |
| Protocol | Bluetooth Low Energy (HID over GATT) |
| Limbaj | C |

Două taskuri independente, sincronizate prin primitive RTOS:

- **Task scanare:** citește matricea, face debounce, actualizează LED-urile, pune evenimentele în coadă
- **Task BLE:** gestionează conexiunea și trimite rapoartele HID
- **Concurență:** coadă de mesaje între taskuri, mutex pe starea comună, ISR -> semafor

## Stadiu actual: prototip pe Nucleo-WB55RG (matrice 4x4 + FreeRTOS)

Matricea de 16 butoane cu diode e citită de un task FreeRTOS, iar evenimentele sunt trimise printr-o coadă către un al doilea task. Fără Bluetooth deocamdată.

### Hardware
- Placă Nucleo-WB55RG (STM32WB55RG), programată prin ST-LINK
- 16 butoane tactile în matrice 4x4, cu câte o diodă 1N4148 în serie (anodul spre buton, catodul spre rând)
- Un LED extern cu rezistență de 330 Ω

### Conexiuni (conector Arduino, pini D0-D7)

| Linie | Pin placă | Pin STM32 | Mod în CubeMX |
|---|---|---|---|
| R0 | D0 | PA3 | GPIO_Output, nivel inițial High |
| R1 | D1 | PA2 | GPIO_Output, nivel inițial High |
| R2 | D2 | PC6 | GPIO_Output, nivel inițial High |
| R3 | D3 | PA10 | GPIO_Output, nivel inițial High |
| C0 | D4 | PC10 | GPIO_Input, Pull-up |
| C1 | D5 | PA15 | GPIO_Input, Pull-up |
| C2 | D6 | PA8 | GPIO_Input, Pull-up |
| C3 | D7 | PC13 | GPIO_Input, Pull-up |

Corespondența D0-D7 și pinii STM32 vine din manualul plăcii (UM2819, Tabelul 9).

### Arhitectura software curentă

```
ScanTask (prioritate AboveNormal) -> [keyQueue] -> CommTask (prioritate Normal)
```

| Element | Configurare |
|---|---|
| Timebase HAL | TIM17 (SysTick e ocupat de FreeRTOS) |
| Tick FreeRTOS | 1000 Hz (1 tick = 1 ms) |
| ScanTask | stivă 256 cuvinte, rulează la fiecare 1 ms (`osDelayUntil`) |
| CommTask | stivă 512 cuvinte, blocat pe coadă (`osWaitForever`) |
| keyQueue | 16 elemente de câte 1 octet (numărul tastei, 0-15) |

- **ScanTask:** activează pe rând fiecare rând (îl pune pe 0), citește coloanele, face debounce și, la o apăsare confirmată, pune `rând * 4 + coloană` în coadă fără să aștepte. Diodele împiedică apăsările fantomă.
- **Debounce:** o schimbare de stare se acceptă dacă rămâne stabilă 5 scanări consecutive (~5 ms).
- **CommTask:** scoate tastele din coadă și scrie `Tasta N (rX cY)` pe portul serial virtual (115200 baud). Doar acest task folosește `printf`, deci nu apar scrieri simultane. Pentru test, tastele 0, 1 și 4 comută LED-urile plăcii (albastru, verde, roșu), iar tasta 5 comută LED-ul extern.
- **Evenimente, nu stări:** taskul de scanare raportează doar momentul apăsării, nu cât timp e ținut butonul.

Codul aplicației e în `Core/Src/main.c`, în zonele `USER CODE`, restul fiind generat de CubeMX.

## Resurse hardware folosite

Timer (scanare), PWM (LED-uri), DMA (LED-uri RGB), ADC (tensiunea bateriei).

## Structura repo-ului

```
firmware/   codul sursă C
hardware/   proiect KiCad (schemă, PCB)
docs/       specificații, schemă bloc, analiză de timp real
tools/      scripturi de test (ex. citire taste cu evdev, măsurare latență)
paper/      articol IEEE (LaTeX)
```

## Analiză de timp real

Latența apăsare -> transmisie radio se măsoară pe placă, cu un pin de test și un analizor logic. Factorii analizați: intervalul de conexiune BLE, prioritățile taskurilor, dimensiunea cozii, debounce. Detalii în `docs/`.

## Build și rulare

1. Deschide STM32CubeIDE cu un workspace separat de folderul proiectului.
2. *File -> Import -> Existing Projects into Workspace* și alege folderul proiectului (fără să bifezi copierea).
3. **Build**, apoi **Run** cu placa conectată pe portul ST-LINK.
4. Terminal serial:
   ```
   minicom -D /dev/ttyACM0 -b 115200
   ```
   (cu *Hardware Flow Control* pe No). Apasă RESET pentru mesajul de întâmpinare.

## Stare

- [x] Prototip pe placă de dezvoltare
- [x] Scanare matrice + debounce
- [x] Matrice 4x4 (16 butoane)
- [x] Taskuri FreeRTOS + coadă
- [x] BLE HID verificat cu exemplul ST (mouse), pe Nucleo-WB55RG
- [ ] Timer hardware 1 ms + semafor din ISR
- [ ] Mutex pe stare comună
- [ ] BLE HID funcțional
- [ ] Măsurători de latență
- [ ] LED-uri de stare (PWM, DMA, ADC baterie)
- [ ] PCB în KiCad
- [ ] Articol IEEE
