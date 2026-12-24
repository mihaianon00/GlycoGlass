<p align="center"><img src="img/tema-sticla.jpg" alt="GlycoGlass, tema Sticlă" width="100%"></p>

<h1 align="center">GlycoGlass</h1>

<p align="center"><b>Glicemia ta, în mijlocul unui laptop frumos.</b><br>Bară, notch, teme și widgeturi pentru Windows, gândite pentru oameni cu diabet: adulți, copii, jucători și cei care au grijă de ei.</p>

<p align="center"><a href="README.en.md"><b>English</b></a> · <a href="GHID.md"><b>Ghidul complet</b></a> · <a href="GlycoGlass-prezentare.pdf"><b>Prezentarea</b></a> · <a href="CONFIDENTIALITATE.md">Datele tale</a> · <a href="AVERTIZARE.md"><b>Avertizare</b></a> · <a href="NORME.md">Norme medicale</a> · <a href="LICENSE">Licența</a></p>

> [!WARNING]
> **Program experimental. Nu este dispozitiv medical.** Nu are marcaj CE, vine fără nicio garanție și îl folosești pe propria răspundere.
>
> **Nu lua decizii medicale după el**: nici doze, nici tratament, nici diagnostic. Valorile, estimarea și alarmele pot fi greșite, pot întârzia sau pot lipsi. Verifică în aplicația oficială a senzorului sau cu glucometrul și lasă pornite alarmele senzorului, ale telefonului și ale pompei.
>
> Citește [avertizarea întreagă](AVERTIZARE.md).

## Ce face

- **Glicemia mereu la vedere**, din Nightscout sau **direct de la telefon, și fără internet** ([cum îl legi](CONECTARE.md): xDrip+, Glucy, Juggluco, GlucoDataHandler, prin Bluetooth, Wi-Fi, hotspot sau cablu): valoare, săgeată, grafic, o estimare pentru peste 15 minute, timp în țintă, insulină activă, ultima doză, vârsta senzorului.
- **Șapte alarme, în trepte**: margine galbenă, apoi roșie sau portocalie, iar la cele grave **tot ecranul**, peste joc sau lucru. Arată și sună la fel în toate temele.
- **Alarmele rămân și când ieși**: te întorci la Windows, iar ele merg mai departe, cu glicemia într-o iconiță lângă ceas.
- **Buton de ajutor** în fiecare temă: mesaj către omul tău cu glicemia, ora, insulina activă, carbohidrații și locul; WhatsApp, telefon și drumul scurt spre 112.
- **Șapte teme** cu iconițele, fundalul, barele și panourile lor, plus culori calde, reci, moderne, blânde sau alese de tine. La **Crăciun** ninge și cântă un colind, pe care îl pornești și îl oprești de pe un clopoțel auriu.
- **Spațial**: trei panouri de sticlă, cu glicemia la mijloc, ziua de azi în stânga și centrul de comandă în dreapta.
- **Copii**: Momo răspunde la întrebările copilului, și cu voce, fără internet; stele pe care le cere copilul și le dă un adult, cu un cod; zona verde și un buton mare „Nu mă simt bine”.
- **Flori**: o melodie liniștită, pornită dintr-o floare, și Iris, cu 16 cartonașe despre sănătatea femeii cu diabet (ciclu, sarcină, menopauză, infecții, inimă), din surse oficiale trecute pe fiecare.
- **Mementouri** scurte, după ghidurile de diabet: apă, mișcare, picioare, controale. **Oprite din start**; pornești numai ce vrei.
- **Fundalul tău**: pui pozele tale în locul celui al temei. Rămân pe laptop.
- **Meniuri după temă** la clic dreapta și butoane rotunde la ferestrele celorlalte programe.
- **Jucători**: starea calculatorului, și în timpul jocului, lista de dinainte de meci, pauze și glicemia într-un colț al jocului.
- **Asistent** gratuit (Modul AI de la Google sau Duck.ai) ori cu cheia ta, locală sau din cloud.
- **Grupurile tale** de diabet, la o apăsare.
- **Înapoi la Windows** cu `Ctrl + Alt + B`, exact cum era. Și înapoi la GlycoGlass, la fel.
- **Ghid în program**: 48 de întrebări cu răspunsuri pe înțelesul oricui, cu căutare și cu „Arată-mi”, plus o pagină **Despre**.
- **Română și engleză**, din Setări sau de la prima pornire.
- **Scris în C++** (C++20), nativ pentru Windows, fără biblioteci externe.
- **Ușor**: sub 30 MB de memorie, în orice temă. [Cifrele, mai jos](#cât-consumă).

<table>
<tr><td><img src="img/tema-spatial.jpg" alt="Spațial"></td><td><img src="img/tema-copii.jpg" alt="Copii"></td></tr>
<tr><td><img src="img/tema-jucatori.jpg" alt="Jucători"></td><td><img src="img/tema-flori.jpg" alt="Flori"></td></tr>
<tr><td><img src="img/tema-jungla.jpg" alt="Junglă"></td><td><img src="img/tema-craciun.jpg" alt="Crăciun"></td></tr>
</table>

## Instalare

1. Descarcă `GlycoGlass-instalare.exe` din [versiuni](../../releases).
2. Deschide-l și apasă **Instalează**. Nu cere parolă de administrator.
3. Răspunde la câteva întrebări, câte una pe ecran. Pentru glicemie lipești adresa ta Nightscout.

Se dezinstalează din Setări Windows → Aplicații → GlycoGlass.

### De ce poate avertiza Windows sau antivirusul

Programul **nu este încă semnat digital**, așa că Windows poate arăta „Windows v-a protejat computerul”, iar un antivirus poate da o alarmă falsă. Nu opri antivirusul: verifică amprenta SHA-256 scrisă lângă fiecare versiune, apoi alege **Mai multe informații → Rulează oricum**. Urmează să cerem o semnătură gratuită pentru programe cu cod deschis. Codul e aici, întreg, iar instalatorul se poate construi și de tine.

<!-- VIRUSTOTAL -->

<table>
<tr><td><img src="img/alarma-ecran.jpg" alt="Alarma pe tot ecranul"></td><td><img src="img/telefon.jpg" alt="Glicemia direct de la telefon"></td></tr>
</table>

## Cât consumă

Făcut pe Windows 11 și încercat și pe un Windows 10 adevărat (22H2, ultima versiune, într-un calculator virtual): instalarea, actualizarea, toate cele șapte teme, barele, alarma, repornirea și dezinstalarea. Sunetul, repausul, Wi-Fi și Bluetooth nu s-au putut încerca acolo. Ar trebui să meargă de la versiunea 1809 în sus.

Măsurat pe 23 decembrie 2026, pe un laptop cu Windows 11, ecran 3072×1920, cu date inventate și efectele oprite. Cifrele sunt memorie privată, adică folosită numai de program.

| Ce | Memorie | Procesor, în repaus |
|---|---|---|
| Partea vizibilă (`app.exe`) în Sticlă, Crăciun, Flori, Junglă, Copii | 13–14 MB | cel mult 0,01% din tot laptopul |
| Partea vizibilă în Jucători | 22 MB | circa 0,03% |
| Partea vizibilă în Spațial, cu panouri mari de sticlă | 26 MB | circa 0,03% |
| Paznicul alarmelor (`guard.exe`) | circa 3 MB | circa 0,01% |

- Cât o alarmă ține tot ecranul, paznicul urcă la circa 10 MB.
- Când deschizi multe panouri la rând, partea vizibilă urcă pentru scurt timp la 30–42 MB, apoi coboară la loc.
- Programele și Fișierele sunt ferestre separate: consumă doar cât sunt deschise.
- Efectele care se mișcă (ninsoare, petale, scântei) folosesc mai mult procesor. Se opresc pe ecran complet și la alarmă; pe baterie merg mai încet și le poți opri.
- Verifici singur în **Task Manager → Detalii**, la `app.exe` și `guard.exe`. Coloana obișnuită „Memorie” poate arăta mai mult, fiindcă numără și fișiere Windows împărțite cu alte programe.

E mic pentru că e scris nativ, în C++, fără browser și fără biblioteci adăugate.

## Datele tale rămân la tine

Fără cont, fără statistici, fără reclame, nimic trimis autorilor. Programul vorbește doar cu Nightscout-ul sau cu telefonul tău și, numai dacă alegi tu, cu persoana de ajutor, asistentul, grupurile și GitHub, pe care îl întreabă o dată pe zi de o versiune nouă. Lista completă, legătură cu legătură, e în [CONFIDENTIALITATE.md](CONFIDENTIALITATE.md) și în program, la **Datele mele**. O probă automată cade dacă în cod apare o legătură nouă care nu e declarată.

## Pentru cine vrea să construiască

C++20 nativ, fără biblioteci externe. Trebuie Visual Studio 2022 Build Tools, cu uneltele C++ și CMake.

```powershell
.\build.cmd release none     # app.exe, guard.exe, GlycoGlass-instalare.exe în build\release
.\build.cmd debug            # construiește și rulează toate probele (cere și Python, pentru serverul de probă)
.\build\release\app.exe --demo steady --fara-sunet   # date inventate: steady, falling, low, very_low, high, old
```

- `guard.exe` citește glicemia, decide alarmele, le arată și le face auzite. Merge și singur.
- `app.exe` desenează tot restul. Fiecare îl repornește pe celălalt dacă se oprește.

## Licența

[GNU GPL v3.0](LICENSE). Îl poți folosi, studia, modifica și da mai departe; cine îl dă modificat mai departe îl ține tot deschis. Vine **fără nicio garanție**, cum scrie în licență și în [avertizare](AVERTIZARE.md).

Copyright (C) 2026 autorii GlycoGlass.

Windows, WhatsApp, Telegram, Google, Facebook, Nightscout și celelalte nume aparțin proprietarilor lor. GlycoGlass nu e legat de ei.
