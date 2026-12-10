# BLE Macropad: controller în timp real pe RTOS

Macropad wireless cu 16 butoane, bazat pe un microcontroler ARM cu Bluetooth Low Energy. Apăsările sunt citite în timp real și trimise laptopului ca tastatură BLE (HID over GATT), pentru a executa comenzi pe laptop.

Proiect pentru disciplina *Sisteme Distribuite și de Timp Real*.

## Stadiu actual: prototip pe Nucleo-WB55RG (matrice 4x4)

Faza intermediară, fără RTOS și fără Bluetooth: citirea unei matrice de 16 butoane cu diode, cu debounce.

### Hardware
- Placă Nucleo-WB55RG (STM32WB55RG), programată prin ST-LINK
- 16 butoane tactile în matrice 4x4, cu câte o diodă 1N4148 în serie (anodul spre buton, catodul spre rând)
- Un LED extern cu rezistență de 330 Ω, comandat de S11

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

### Cum funcționează codul
1. **Scanare pe rânduri:** pe rând, fiecare rând se pune pe 0 (activ), iar celelalte rămân pe 1. Dacă un buton de pe rândul activ e apăsat, coloana lui citește 0. Diodele împiedică apăsările fantomă.
2. **Debounce:** o schimbare de stare se acceptă doar dacă rămâne stabilă 2 scanări consecutive (~40 ms), deci zgomotul de contact e ignorat.
3. **Detectarea apăsării:** funcția `on_press()` rulează o singură dată, când butonul trece din liber în apăsat, indiferent cât timp e ținut.
4. **Acțiuni:** fiecare apăsare scrie `Buton rX cY (tasta N)` pe portul serial virtual (115200 baud), cu `N = rând * 4 + coloană` (0-15). În plus, S00, S01 și S10 comută LED-urile plăcii (albastru, verde, roșu), iar S11 comută LED-ul extern.

Scanarea se face prin polling, cu `HAL_Delay(20)` în bucla principală. Va fi înlocuită cu un timer hardware la 1 ms și un task FreeRTOS.


## Funcționalități

- Matrice 4x4 de butoane, scanată de un timer hardware la 1 ms, cu debounce
- Trimitere taste prin BLE (HID over GATT), fără drivere sau software pe laptop
- Feedback local pe LED-uri: tasta apăsată, starea conexiunii BLE, nivelul bateriei
- Alimentare de la acumulator Li-Po, încărcare prin USB-A
- PCB propriu, proiectat în KiCad

## Arhitectură

| Componentă | Alegere |
|---|---|
| Microcontroler | STM32WB55 |
| RTOS | FreeRTOS |
| Protocol | Bluetooth Low Energy (HID over GATT) |
| Limbaj | C |

Două taskuri independente, sincronizate prin primitive RTOS:

- **Task scanare:** citește matricea, face debounce, actualizează LED-urile, pune evenimentele în coadă
- **Task BLE:** gestionează conexiunea și trimite rapoartele HID
- **Concurență:** coadă de mesaje între taskuri, mutex pe starea comună, ISR -> semafor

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

```
# de completat după alegerea platformei
```

## Stare

- [x] Prototip pe placă de dezvoltare
- [x] Scanare matrice 2x2 + debounce
- [x] Matrice 4x4
- [ ] BLE HID funcțional
- [ ] Taskuri FreeRTOS, coadă, mutex
- [ ] Măsurători de latență
- [ ] PCB în KiCad
- [ ] Articol IEEE
