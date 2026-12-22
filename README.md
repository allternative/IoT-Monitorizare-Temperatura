# Monitorizare de la distanță a temperaturii

Proiect sincretic 1A · Sisteme cu microcontrolere și IoT industriale · Tema 5

Un ESP32 simulat în Wokwi citește temperatura de la un DHT22 și o publică prin MQTT. Node-RED validează datele și le salvează în SQLite. Pagina web prezintă evoluția temperaturii, minima, media și maxima ultimelor 30 de citiri.

| Fișier | Rol |
|---|---|
| Temp_sensor/Temp_sensor.ino | Programul ESP32, inclusiv alerta locală |
| Temp_sensor/diagram.json | Circuitul Wokwi |
| Temp_sensor/libraries.txt | Bibliotecile Arduino necesare |
| flow.json | Fluxul Node-RED complet cu SQLite, interfață web și teste manuale |
| test.cjs | Verificări locale ale funcțiilor din flux |

## 1. Pornirea receptorului

Pe macOS, cu Node.js și npm instalate, deschide un terminal și rulează comenzile într-un director separat de codul sursă. Versiunea Node.js folosită la demonstrație a fost 26.15.1.

```bash
mkdir -p ~/IoT5
cd ~/IoT5
npm install node-red node-red-node-sqlite
npx node-red --userDir "$PWD"
```

1. Deschide [editorul Node-RED](http://localhost:1880).
2. În meniul din dreapta sus selectează **Import → select a file to import**, alege fișierul flow.json și apasă **Import**, apoi **Deploy**. Importă o singură dată. Dacă fluxul este deja instalat, evită dublarea rutei /temperatura.
3. Verifică indicatorul „connected” de sub nodul ESP32. Deschide [pagina de monitorizare](http://localhost:1880/temperatura) pe calculatorul receptor. Înainte de prima recepție, pagina afișează „Aștept date”.
4. Lasă terminalul deschis. Pentru oprire apasă Ctrl+C. Pentru repornire revino în ~/IoT5 și repetă ultima comandă.

## 2. Simularea în Wokwi

Într-un [proiect ESP32](https://wokwi.com/projects/new/esp32), copiază conținutul fișierului Temp_sensor.ino în fila principală .ino și conținutul fișierului diagram.json în fila cu același nume. Adaugă prin Library Manager bibliotecile PubSubClient și DHTNEW de Rob Tillaart. Placa ESP32 include biblioteca WiFi.

DHT22 este alimentat la 3V3 și conectat la GND. Pinul SDA este legat la GPIO 4. Pornește simularea și urmărește consola serială la 115200 baud. După conectarea la Wokwi-GUEST și la brokerul MQTT, programul încearcă o citire la fiecare 10 secunde de simulare. La o citire invalidă, programul omite publicarea și reîncearcă la următorul interval.

| Parametru MQTT | Valoare |
|---|---|
| Broker public | test.mosquitto.org |
| Port | 1883 |
| Topic | ps1a/71c39bd5/camera1/temperatura |
| Mesaj | Număr în grade Celsius, de exemplu 23.5 |

Folosește numai valori simulate. Conexiunea la broker este publică, fără autentificare și fără criptare. Pentru demonstrații independente, schimbă identificatorul topicului în program și în nodul MQTT ESP32, păstrând aceeași valoare în ambele locuri. Păstrează editorul Node-RED în rețeaua locală.

## 3. Verificarea aplicației

Modifică temperatura apăsând pe DHT22. Așteaptă o citire validă și apoi actualizarea paginii înainte de următoarea modificare.

| Acțiune | Rezultat așteptat |
|---|---|
| Setare la 23,5 °C | Stare normală |
| Creștere la 32,4 °C | Alertă în consolă și pe pagina web |
| Revenire la 29,6 °C | Stare normală |
| Oprirea emițătorului | Avertizarea „Date vechi” la prima actualizare după mai mult de 30 s fără o citire nouă |

Pagina solicită date la 5 secunde. Alerta este activă numai peste 30 °C. Ora de recepție se salvează în UTC și se afișează în fusul Europe/Bucharest. Graficul și statisticile folosesc cel mult 30 de înregistrări, iar tabelul afișează prima dată cea mai recentă citire.

Pentru teste fără Wokwi, butoanele Test din Node-RED injectează direct valori în nodul Validare. Valorile numerice acceptate intră în același istoric ca mesajele MQTT. Test abc trebuie respins și semnalat în Debug. Pentru teste izolate, rulează din directorul sursă comanda `node test.cjs`. Aceasta verifică funcțiile din flux fără să scrie în baza de date.

## 4. Verificarea bazei de date

Nodul Inițializare creează automat tabelul masuratori în temperaturi.db. Într-un alt terminal, dacă utilitarul sqlite3 este disponibil, rulează comanda de mai jos.

```bash
sqlite3 -readonly -header -column ~/IoT5/temperaturi.db "SELECT * FROM masuratori ORDER BY id DESC LIMIT 10;"
```

Câmpul id este cheia primară. Câmpul primit_utc conține data și ora inserării. Câmpul temperatura_c acceptă valori între −40 și 80 °C, inclusiv. Fișierul bazei de date se generează local.
