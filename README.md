# BLE Macropad: controller în timp real pe RTOS

Macropad wireless cu 16 butoane, bazat pe un microcontroler ARM cu Bluetooth Low Energy. Apăsările sunt citite în timp real și trimise laptopului ca tastatură BLE (HID over GATT), pentru a executa comenzi pe laptop.

Proiect pentru disciplina *Sisteme Distribuite și de Timp Real*.

## Stadiu actual: prototip pe Nucleo-WB55RG (matrice 2x2)

Faza intermediară, fără RTOS și fără Bluetooth: verificarea citirii unei matrice de butoane cu diode.

### Hardware
- Placă Nucleo-WB55RG (STM32WB55RG), programată prin ST-LINK
- 4 butoane tactile în matrice 2x2, cu câte o diodă 1N4148 în serie (anodul spre buton, catodul spre rând)
- Un LED extern cu rezistență de 330 Ω, comandat de S11

### Conexiuni

| Linie | Pin | Mod în CubeMX |
|---|---|---|
| C0 | PC6 (D2) | GPIO_Input, Pull-up |
| C1 | PA10 (D3) | GPIO_Input, Pull-up |
| R0 | PC10 (D4) | GPIO_Output, nivel inițial High |
| R1 | PA15 (D5) | GPIO_Output, nivel inițial High |

### Cum funcționează codul
1. **Scanare pe rânduri:** pe rând, fiecare rând se pune pe 0 (activ), iar celelalte rămân pe 1. Dacă un buton de pe rândul activ e apăsat, coloana lui citește 0. Diodele împiedică apăsările fantomă.
2. **Debounce:** o schimbare de stare se acceptă doar dacă rămâne stabilă 2 scanări consecutive (~40 ms), deci zgomotul de contact e ignorat.
3. **Detectarea apăsării:** funcția `on_press()` rulează o singură dată, când butonul trece din liber în apăsat, indiferent cât timp e ținut.
4. **Acțiuni:** S00, S01 și S10 comută LED-urile plăcii (albastru, verde, roșu), S11 comută LED-ul extern. Fiecare apăsare scrie `Buton rX cY` pe portul serial virtual (115200 baud).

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
- [ ] Matrice 4x4
- [ ] BLE HID funcțional
- [ ] Taskuri FreeRTOS, coadă, mutex
- [ ] Măsurători de latență
- [ ] PCB în KiCad
- [ ] Articol IEEE
