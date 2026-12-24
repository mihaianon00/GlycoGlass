# Leagă telefonul de laptop

[Read in English](CONECTARE.en.md) · [Ghidul întreg](GHID.md) · [Prima pagină](README.md)

GlycoGlass poate citi glicemia **direct din aplicația de pe telefon**, ca un ceas, și fără internet pe laptop. Ai nevoie de un telefon **Android** cu una dintre aplicațiile de mai jos. Cu iPhone nu merge așa: acolo folosește Nightscout.

> Nu este dispozitiv medical. Lasă pornite alarmele senzorului și ale telefonului. [Avertizarea întreagă](AVERTIZARE.md).

**Pe scurt**

1. Pornești serverul din aplicația de pe telefon.
2. Legi laptopul de telefon. Cel mai comod e prin **Bluetooth**, fără cablu.
3. În GlycoGlass apeși **Conectare**. Programul te duce pas cu pas și caută singur telefonul.

Butonul **Conectare** e pe HUD, în bara de sus, în meniul din clic dreapta și la iconița de lângă ceas. Un punct galben pe el înseamnă că nu vin valori noi.

![Ghidul din program](img/telefon.jpg)

## 1. Pornește serverul din aplicație

Alege aplicația ta. Numele butoanelor sunt cele din aplicație.

### Glucy (fostul JugglucoNG)

1. Deschide Glucy și apasă **Settings**, jos în dreapta.
2. Coboară la **Sharing** și apasă pe **Web server**.
3. Pornește **Active**.
4. Oprește **Local only**. **Use SSL** rămâne oprit.

Opțional, scrie o cheie la **api_secret**. O scrii apoi și în GlycoGlass.

### xDrip+

1. Deschide xDrip+ → **Settings** (Setări).
2. Intră la **Inter-app settings** (Setări intre aplicații).
3. Pornește **xDrip Web Service** (Serviciu Web xDrip).
4. Pornește **Open Web Service** (Serviciu de internet).

Opțional, pune o cheie la **Web service secret**.

**Ai aplicația Dexcom și vrei ca xDrip+ să citească din ea, fără internet:** în xDrip+ → Settings → **Hardware Data Source** alege **Companion App**, apoi dă-i voie să vadă notificările, când te întreabă Android. xDrip+ ia valoarea din notificarea aplicației Dexcom. Senzorul rămâne legat la Dexcom, ca înainte.

### GlucoDataHandler

1. Deschide meniul cu trei puncte → **Settings** → **Watch**.
2. Intră la **Garmin and Fitbit watches**.
3. Pornește **Local web server**.
4. Mai jos, la **Advanced**, pornește **Open web server**.

Opțional, pune un **API Secret**.

**Ai aplicația Dexcom și vrei să citească din ea, fără internet:** în GlucoDataHandler → **Sources** pornește **Notification Reader (Beta)** și alege aplicația Dexcom. Dă-i voie să vadă notificările.

### Juggluco

1. Deschide meniul din stânga → **Settings**.
2. **Exchange data** → **Web server**.
3. Pornește **Active**.
4. Oprește **Local only** și **Use SSL**.

### Are nevoie telefonul de internet?

- **Nu**, dacă aplicația citește senzorul direct sau din notificarea aplicației Dexcom.
- **Da**, dacă aplicația ta ia glicemia din Nightscout sau din alt cont de pe internet. Laptopul poate fi fără internet, dar telefonul nu.

## 2. Leagă laptopul de telefon

### Prin Bluetooth, fără cablu (recomandat)

1. **Pe telefon, pornește „Tethering prin Bluetooth”.** Cel mai simplu: deschide Setări și caută „tethering”. Drumul pentru fiecare marcă e [mai jos](#unde-e-tethering-pe-telefonul-tău).
2. **Tot pe telefon, deschide Setări → Bluetooth și lasă ecranul așa.** Android se arată altor aparate numai cât stă deschis ecranul acesta. Dacă îl închizi, laptopul nu vede telefonul, oricât ar căuta.
3. **În GlycoGlass: Conectare → Telefonul meu → Bluetooth → Găsește telefonul.** Alege-ți telefonul și compară codul de pe cele două ecrane. Dacă e același, apasă „Da” pe laptop și „Asociere” pe telefon.
4. **Alătură laptopul la rețeaua telefonului.** Apasă **Deschide în Windows**, intră pe rândul telefonului și, lângă **Personal Area Network (PAN)**, apasă **Join** (Asociere), apoi **Connect** (Conectare). Pașii Microsoft sunt [aici](https://support.microsoft.com/ro-RO/Windows/Hardware/Bluetooth/connect-to-a-bluetooth-network-in-windows).

Împerecherea se face o singură dată. După ce pornești din nou laptopul sau telefonul, poate fi nevoie să apeși iar **Connect**.

### Pe același Wi-Fi

Acasă, cu telefonul și laptopul pe același Wi-Fi, nu mai ai nimic de făcut: treci direct la pasul 3. Nu folosi legătura aceasta pe un Wi-Fi public.

### Prin hotspot

Pornește hotspotul de pe telefon, apoi, pe laptop, alege-l din lista Wi-Fi. Data viitoare se leagă singur.

### Prin cablu USB, ca rezervă

1. Leagă telefonul cu un cablu care duce și date, nu numai curent.
2. Pe telefon, caută „tethering” în Setări și pornește **Tethering prin USB**. Butonul se poate apăsa numai cu cablul pus.
3. Așteaptă câteva secunde. În Windows apare o rețea nouă, ca un cablu de internet.

**Ce trebuie instalat?**

- **Windows 11:** nimic. Windows are deja ce trebuie pentru amândouă felurile de telefoane ([lista Microsoft](https://learn.microsoft.com/en-us/windows-hardware/drivers/usbcon/supported-usb-classes): RNDIS și NCM).
- **Windows 10:** de obicei nimic. Unele telefoane noi folosesc însă felul NCM, pe care Windows 10 nu îl are. Dacă rețeaua nu apare: Manager dispozitive → apasă dreapta pe aparatul cu semnul exclamării → Actualizare driver → Caută pe computer → Alege din listă → Plăci de rețea → Microsoft → **Remote NDIS Compatible Device** (sfat din [forumul Google Pixel](https://support.google.com/pixelphone/thread/376508958/usb-tethering-is-not-working-with-my-pc-in-device-manager-it-shows-that-cdc-ncm-driver-not-installe?hl=en)). Sau treci pe Bluetooth.
- **Samsung:** are și un [driver al lui](https://developer.samsung.com/android-usb-driver), făcut pentru programatori. Încearcă-l numai dacă telefonul nu apare. Ia-l doar de pe pagina Samsung.
- **„Depanare USB” nu îți trebuie.** Las-o oprită.

### Unde e „tethering” pe telefonul tău

Merge la orice Android: deschide Setări și scrie „tethering” în căutare. Sau trage de sus în jos și ține apăsat pe pătratul **Hotspot** ([ajutorul Google](https://support.google.com/android/answer/9059108?hl=en)).

| Telefonul | Drumul în Setări | De unde știm |
|---|---|---|
| Samsung | Conexiuni → Hotspot mobil și Tethering | încercat pe un Samsung Galaxy |
| Google Pixel | Network & internet → Hotspot & tethering | [ajutorul Google](https://support.google.com/pixelphone/answer/2812516) |
| Motorola | Network & internet → Hotspot & tethering | [ajutorul Motorola](https://help.motorola.com/hc/3378/60/global/en-us/jcb1208161452.html) |
| Xiaomi, Redmi, POCO | Portable hotspot → Bluetooth tethering; pe cele noi, la Connection & sharing | [asistența Xiaomi](https://www.mi.com/global/support/faq/details/KA-492590/) |
| Honor | Mobile network → Personal hotspot → More | [asistența Honor](https://honor.com/my/support/content/en-us15834550) |
| OnePlus, OPPO, realme | Connection & sharing; pe OnePlus mai vechi, Wi-Fi & network → Hotspot & tethering | [ghid TechBone](https://www.techbone.net/oneplus/smartphone/bluetooth-tethering) |

Numele se schimbă de la o versiune la alta și de la o limbă la alta. **Am putut încerca pe viu numai Samsung**; la celelalte, pașii vin din documentație. Dacă la telefonul tău e altfel, scrie-ne la Issues.

## 3. Lasă GlycoGlass să îl găsească

Apasă **Conectare → Telefonul meu → Caut**. Dacă ai pus o cheie în aplicație, scrie-o în câmpul ei. Când îl găsește, îți arată pe loc glicemia, ca s-o compari cu telefonul.

Programul îl caută întâi la adresa știută, apoi pe legătura Bluetooth, pe cablu și pe hotspot, apoi în rețeaua de acasă. Dacă nu îl găsește, scrie tu adresa telefonului.

Poți avea și Nightscout, și telefonul. Programul ia valoarea mai nouă, oricare ar fi drumul.

## Dacă nu merge

| Ce vezi | Ce faci |
|---|---|
| „Nu văd niciun telefon” | Deschide Setări → Bluetooth pe telefon și lasă ecranul aprins. Apasă din nou „Găsește telefonul”. |
| Vezi căștile, senzorul sau televizorul, dar nu telefonul | La fel: ecranul Bluetooth de pe telefon trebuie să stea deschis. Senzorul nu se leagă de laptop și nu trebuie atins. |
| Împerecheate, dar telefonul nu își împarte rețeaua | Pornește „Tethering prin Bluetooth” pe telefon și apasă din nou „Găsește telefonul”. |
| În Windows nu apare „Join” | Închide fereastra Setări din Windows și deschide-o din nou. Dacă tot nu apare, oprește și pornește tethering pe telefon. |
| „Serverul aplicației nu răspunde” | Pe telefon, în aplicație: serverul pornit, „Local only” oprit (Glucy, Juggluco) sau „Open Web Service” / „Open web server” pornit (xDrip+, GlucoDataHandler). |
| Cere o cheie | Scrie în GlycoGlass aceeași cheie ca în aplicație. |
| Îl găsește, dar valoarea e veche | Uită-te în aplicația de pe telefon. Dacă ia datele din internet, telefonul trebuie să aibă internet. |
| „Tethering prin Bluetooth” lipsește sau nu pornește | Unii operatori îl opresc. Folosește Wi-Fi-ul de acasă sau hotspotul. |

## Bine de știut

- **Datele mobile.** Dacă laptopul nu are alt internet, îl folosește pe al telefonului: prin Bluetooth, hotspot și cablu se pot consuma datele tale mobile.
- **Cine poate vedea glicemia.** Cât serverul e pornit și deschis, oricine din aceeași rețea o poate citi. Pune o cheie în aplicație și folosește numai rețele ale tale.
- **Nimic nu pleacă pe internet** pe legătura aceasta: laptopul vorbește direct cu telefonul. Vezi [CONFIDENTIALITATE.md](CONFIDENTIALITATE.md).
- **Ce s-a încercat.** Cu Glucy, pe un Samsung Galaxy, au mers Wi-Fi, cablul USB și Bluetooth. Pentru xDrip+, Juggluco și GlucoDataHandler, pașii și felul în care răspund au fost verificați în codul lor public, nu pe un telefon.
- xDrip+, Glucy, Juggluco, GlucoDataHandler și Dexcom sunt ale autorilor lor. GlycoGlass nu are legătură cu ei.
