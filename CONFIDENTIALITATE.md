# Datele tale

Pe scurt: **GlycoGlass nu are cont, nu are statistici, nu are reclame și nu trimite nimic autorilor.** Glicemiile și setările stau pe laptopul tău. Pleacă de acolo numai ce hotărăști tu, spre cine hotărăști tu.

Aceleași lucruri le vezi, cu datele tale, în program: **Setări → Date → Datele mele**.

## Ce se ține pe laptop

Totul stă în `%LOCALAPPDATA%\DiabetLaptop`, în profilul tău Windows.

| Ce | Pentru ce | Cât timp |
|---|---|---|
| Glicemiile citite | graficul, timpul în țintă, alarmele | cel mult 4 luni calendaristice, apoi se șterg singure |
| Setările | tema, aranjarea, pragurile, persoana de ajutor (nume, telefon, adresă, dacă le scrii) | până le ștergi; ultimele 10 copii, ca să nu le pierzi |
| Programe, foldere și fișiere folosite recent | lansatorul și raftul | se înnoiesc singure; le poți opri |
| Iconițe și fundaluri | copii făcute de program, ca să meargă repede | se refac singure |
| Pozele tale puse ca fundal | o copie, fără locul și data scrise în poză | până le scoți din ecranul „Fundal” |
| Când a apărut ultima dată fiecare memento și stelele copilului | ca să nu se repete și ca stelele să se strângă | se rescriu mereu |
| Când a plecat ultimul mesaj de ajutor | ca să știi dacă a ajuns | doar ultimul |

Cheile (Nightscout, telefon, Telegram, asistent) și codul adultului de la stele stau separat, în **Credential Manager**, seiful Windows. Nu se scriu în fișiere, nu apar pe ecran și nu intră în copia pe care o salvezi.

Textele copiate (Ctrl+C) apar în bara de sus ca să le refolosești. Se țin **numai în memorie**, cel mult 30, și dispar când închizi programul. Cele marcate ca parole de managerele de parole sunt sărite. Se opresc din Setări → Notch.

## Tot ce poate ieși de pe laptop

| Legătura | Când | Ce pleacă | Cine primește |
|---|---|---|---|
| **Nightscout** | la câteva minute, după ce ai scris adresa | o cerere de citire și cheia ta, dacă ai pus una. Nu scriem nimic acolo | serverul tău Nightscout |
| **Telefonul tău** | la câteva zeci de secunde, numai dacă l-ai legat | o cerere de citire și cheia, dacă ai pus una. Nu trece prin internet. Când îl cauți, sau când și-a schimbat adresa, cel mult o dată la 10 minute, programul întreabă aparatele din rețeaua ta dacă au aplicația de glicemie | aplicația de pe telefonul tău, prin Bluetooth, Wi-Fi-ul de acasă, hotspot sau cablu |
| **Mesajul de ajutor** | când apeși „Ajutor” → „Trimite” sau, numai dacă ai pornit asta, când nu răspunzi la alarma de glicemie mică | numele scris de tine, glicemia, insulina activă, carbohidrații, ora, locul | persoana ta, prin serviciul ales de tine: ntfy, Telegram sau adresa ta |
| **WhatsApp, telefon, 112** | numai când apeși | se deschide aplicația de pe laptop, cu mesajul scris. Tu apeși „Trimite” sau „Sună” | cine alegi tu |
| **Asistentul din browser** | numai când apeși | întrebarea scrisă de tine | Google sau Duck.ai, cum alegi |
| **Asistentul cu cheia ta** | numai când apeși | întrebările și răspunsurile din fereastra deschisă. Glicemia nu se adaugă | serviciul a cărui adresă ai scris-o (poate fi un model de pe laptop) |
| **Versiunea nouă** | o dată pe zi, numai dacă ai pornit „Anunță-mă când apare o versiune nouă” | întrebarea „care e ultima versiune?”, cu numele GlycoGlass. Nimic despre tine sau glicemiile tale. Ca orice pagină deschisă, GitHub vede adresa ta de internet | GitHub, unde e publicat programul. Autorii nu află cine a întrebat |
| **Pagina proiectului** | numai când apeși, din „Despre” sau din „Ghid” | se deschide pagina în browser | GitHub |
| **Grupurile** | numai când apeși | se deschide pagina în browser | Facebook sau site-ul grupului |

**Momo**, din tema Copii, și **Iris**, din tema Flori, răspund din texte aflate pe laptop, iar vocea lor e cea din Windows: nu trimit nimic. Nici mementourile nu folosesc internetul.

Altceva nu există. Programul nu descarcă și nu instalează nimic singur, nu raportează erori și nu citește ecranul, tastatura sau fișierele tale ca să le trimită undeva. În cod, proba `my_data_nothing_hidden_leaves` cade dacă cineva adaugă o legătură nouă fără să o declare.

Mesajul automat este **oprit** până când alegi serviciul și apeși „Sunt de acord”. Poți retrage acordul oricând, din același loc.

### Bine de știut despre serviciile altora

- **Google Play și App Store**: se deschid în browser numai când apeși butoanele lor, ca omul tău să găsească aplicația ntfy. Programul nu le trimite nimic.
- **ntfy.sh**: oricine știe numele lung al canalului poate citi mesajele, deci poartă-te cu el ca și cu o parolă. Serverul păstrează mesajele o vreme (12 ore, după [documentația lor](https://docs.ntfy.sh/publish/)). Îți poți pune propriul server ntfy.
- **Telegram**: mesajele trec prin serverele Telegram. Verifică numele persoanei găsite, afișat în setări.
- **Google, Duck.ai, Facebook, WhatsApp**: au regulile lor. Nu scrie acolo date pe care nu vrei să le afle.

## Drepturile tale, direct din program

- **Vezi** ce se ține și ce pleacă: Setări → Date → Datele mele.
- **Ia o copie**: „Salvează o copie” (fișiere JSON, CSV și text, ușor de citit).
- **Șterge glicemiile** sau **șterge tot**: setările, istoricul, cheile și pornirea odată cu Windows.
- **Corectează** orice: din Setări.

Fiindcă autorii nu primesc nimic, nu au ce să vadă, să corecteze sau să șteargă pentru tine. Pentru datele din Nightscout, Telegram și celelalte, întrebi serviciul respectiv.

## GDPR

GDPR nu se aplică prelucrării făcute de un om în scop strict personal sau casnic (art. 2 alin. 2 lit. c). Autoritatea franceză pentru date (CNIL) explică și partea programului: când omul pornește singur prelucrarea, o ține sub controlul lui, iar cel care a făcut programul nu mai poate ajunge la date, acesta „doar pune la dispoziție un program” ([Recomandarea pentru aplicații mobile, secțiunea 3.3](https://cnil.fr/sites/cnil/files/2025-05/recommendation-mobiles-app.pdf)). Așa e construit GlycoGlass.

Dacă îl folosești la școală, la cabinet sau la serviciu, ori pentru datele altor oameni în afara familiei, regula casnică nu te mai acoperă și ai obligații proprii.

Documentul acesta explică ce face programul. Nu este consultanță juridică.
