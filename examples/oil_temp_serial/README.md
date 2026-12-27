# ELM327 -> ESP32: temperatura oleju BMW na Serial Monitor

Minimalny przykład oparty na projekcie głównym, ale **bez ekranu CYD i bez LVGL**:
ESP32 łączy się z adapterem ELM327 po Bluetooth Classic, konfiguruje go i co sekundę
wypisuje temperaturę oleju silnika na Serial Monitor.

```
[OIL] BMW  90.0 C   | resp: 612076C1004584A38
```

## Jak to działa

1. `setup()` uruchamia `Serial` (115200) i `BluetoothSerial` z PIN-em `1234`.
2. `loop()` łączy się z adapterem (MAC z sekcji konfiguracji) i wysyła sekwencję AT:
   `ATZ`, `ATE0`, `ATL0`, `ATS0`, `ATH1`, `ATSP6`.
3. W trybie BMW dodatkowo (rozszerzone adresowanie D-CAN, potrzebne dla N47):

   | Komenda | Znaczenie |
   | --- | --- |
   | `ATSH6F1` | nagłówek żądania (ECU silnika 0x6F1) |
   | `ATFCSH6F1` / `ATFCSD12300F02` / `ATFCSM1` | własna ramka flow-control |
   | `ATCEA12` | adres rozszerzony 0x12 |
   | `ATCRA612` | filtr odpowiedzi (0x612) |

4. Odczyt: `2C100458` (service `2C`, lokalne ID `1004`, parametr `58`) → odpowiedź
   zawiera echo `6C 10 04 58` i dwa bajty danych; `°C = raw * 0.01 - 100`.
5. Gdy BMW nie odpowie (np. inny silnik), po dwóch nieudanych próbach program sam
   przełącza się na standardowy PID `01 5C` (`°C = A - 40`). Można to wyłączyć
   stałą `USE_STANDARD_PID_FALLBACK`.

## Kompilacja i wgranie

```bash
cd examples/oil_temp_serial
pio run -t upload -t monitor
```

albo ręcznie:

```bash
pio run -t upload
pio device monitor -b 115200
```

## Konfiguracja

W `src/main.cpp`, sekcja `USER CONFIG`:

| Stała | Opis |
| --- | --- |
| `ELM_MAC[6]` | adres MAC Twojego adaptera ELM327 (`AT+BTADDR` / aplikacja BT) |
| `BT_PIN[]` | PIN parowania (zwykle `1234` lub `0000`) |
| `SAMPLE_INTERVAL_MS` | co ile odpytywać ECU (domyślnie 1000 ms) |
| `BMW_OIL_DATA_OFFSET` | przesunięcie bajtów danych za echem (zwykle `0`) |
| `USE_STANDARD_PID_FALLBACK` | czy pozwolić na automatyczne przejście na PID `01 5C` |

## Diagnostyka

Każda linia zawiera surową odpowiedź adaptera (`| resp: ...`), a przy starcie
wypisywany jest pełny dialog konfiguracji – to najszybszy sposób sprawdzenia,
co realnie zwraca ECU.

| Objaw | Przyczyna / co zrobić |
| --- | --- |
| `[BT] Nie udalo sie polaczyc` | zły MAC, brak sparowania, adapter zajęty przez telefon |
| `ATZ -> <timeout>` | adapter nie odpowiada – sprawdź PIN i zasilanie |
| `[OIL] --- (NO DATA ...)` | ECU nie obsługuje `2C100458`; sprawdź, czy działa tryb `015C` |
| `7F 2C 12` | ECU odrzucił żądanie – zły nagłówek/adres; spróbuj usunąć `ATCRA612` |
| wartość bzdurna (np. `-80 C`) | zmień `BMW_OIL_DATA_OFFSET` (0, 1, 2…) patrząc na `resp` |
| `121 C` stale | silnik zimny / inny model ECU – sprawdź PID dla swojego silnika |

> ⚠️ PID BMW `2C100458` jest specyficzny dla BMW serii E z silnikiem N47 (D-CAN).
> Na innych silnikach zadziała najwyżej fallback `01 5C`.

## Różnice względem projektu głównego

* brak LVGL/TFT i `pumpUi()` – nic nie trzeba „podtrzymywać” w trakcie odczytu,
* dodane pełne adresowanie rozszerzone BMW (`ATSH6F1`, `ATCEA12`, flow control),
  którego nie ma w `src/elm327.cpp`,
* parser szuka echa `6C 10 04 58` w odpowiedzi (a nie pierwszych 4 znaków po
  nagłówku), dzięki czemu działa niezależnie od spacji, nagłówka `612`/`7E8`
  i liczby ramek,
* wypisywany jest surowy odczyt oraz czytelne komunikaty błędów.
