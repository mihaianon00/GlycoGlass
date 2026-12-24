# Ghidul GlycoGlass

Tot ce poate face programul, pe înțelesul oricui. Pozele au date inventate.

- [1. Ce este](#1-ce-este)
- [2. Instalarea](#2-instalarea)
- [3. Prima pornire, pas cu pas](#3-prima-pornire-pas-cu-pas)
- [4. Ecranul](#4-ecranul)
- [5. Temele și culorile](#5-temele-și-culorile)
- [6. Alarmele](#6-alarmele)
- [7. Butonul Ajutor](#7-butonul-ajutor)
- [8. Asistentul și browserul](#8-asistentul-și-browserul)
- [9. Grupurile](#9-grupurile)
- [10. Pentru copii](#10-pentru-copii)
- [11. Iris și mementourile](#11-iris-și-mementourile)
- [12. Pentru jucători](#12-pentru-jucători)
- [13. Bara, notch-ul, programele și fișierele](#13-bara-notch-ul-programele-și-fișierele)
- [14. Înapoi la Windows și din nou la GlycoGlass](#14-înapoi-la-windows-și-din-nou-la-glycoglass)
- [15. Datele tale](#15-datele-tale)
- [16. Dezinstalarea](#16-dezinstalarea)
- [17. Tastele](#17-tastele)
- [18. Dacă ceva nu merge](#18-dacă-ceva-nu-merge)

---

## 1. Ce este

GlycoGlass pune glicemia ta în mijlocul ecranului, într-un laptop care arată frumos și curat. O citește din pagina ta Nightscout, te anunță când scade sau crește și îți pune la îndemână un buton de ajutor.

> **Program experimental. Nu este dispozitiv medical și nu îți spune ce doză să iei.** Vine fără garanții, pe propria răspundere. Citește [avertizarea](AVERTIZARE.md). Lasă pornite alarmele senzorului, ale telefonului și ale pompei. Cu laptopul închis, adormit sau fără internet, programul nu te poate anunța. Mai multe în [NORME.md](NORME.md).

Programul e scris în **C++**, nativ pentru Windows, fără biblioteci externe; de aceea e mic și pornește repede.

Îți trebuie: un laptop sau calculator cu Windows 11 sau Windows 10 și, pentru glicemie, o pagină Nightscout. Pe Windows 10 a fost încercat pe versiunea 22H2, ultima; de la 1809 în sus ar trebui să meargă la fel. Merge pe orice mărime de ecran, de la laptop mic la monitor lat sau curbat. Fără Nightscout merge tot restul.

## 2. Instalarea

1. Descarcă **GlycoGlass-instalare.exe** din pagina de versiuni a proiectului.
2. Deschide fișierul.
3. Alege dacă vrei iconiță pe birou și dacă programul să pornească de fiecare dată odată cu Windows.
4. Apasă **Instalează**, apoi **Pornește GlycoGlass**.

![Instalatorul](img/instalare.jpg)

Nu cere parolă de administrator și nu descarcă nimic în plus. Când apare o versiune nouă, deschizi noul fișier peste cea veche: setările și glicemiile rămân.

### Cum afli de o versiune nouă

La sfârșitul configurării, programul te întreabă dacă vrei să te anunțe. Dacă îl aveai deja, te întreabă printr-un cartonaș mic, sus în dreapta. Cu acordul tău, întreabă GitHub **o dată pe zi** care e ultima versiune, iar când apare una nouă îți arată ce s-a schimbat:

![Există o versiune nouă](img/versiune.jpg)

- **Descarcă** ia fișierul în browserul tău. Îl deschizi și apeși „Actualizează”.
- **Ce e nou** deschide pagina versiunii, cu toată lista și amprenta fișierului.
- **Mai târziu** îl amână trei zile.

Nu instalează nimic singur, nu trimite date despre tine și nu apare la alarmă, când glicemia e mică, în joc sau pe tot ecranul. Îl pornești și îl oprești din **Setări → Date → Anunță-mă când apare o versiune nouă**.

### „Windows v-a protejat computerul”

Programul **nu este încă semnat digital**. Urmează să cerem una gratuită, pentru proiecte cu cod deschis. Până atunci, Windows poate arăta o fereastră albastră (SmartScreen), iar un antivirus poate da o alarmă falsă. E ce se întâmplă cu orice program nou și nesemnat.

- La fereastra albastră: **Mai multe informații → Rulează oricum**, dar numai dacă ai descărcat fișierul de pe pagina proiectului.
- Compară amprenta SHA-256 a fișierului cu cea scrisă lângă descărcare. În PowerShell: `Get-FileHash .\GlycoGlass-instalare.exe`
- Nu opri antivirusul. Dacă blochează fișierul, spune-ne în „Issues”.

## 3. Prima pornire, pas cu pas

Sus, în dreapta, alegi **română** sau **engleză**. Programul te întreabă câte un lucru pe ecran. Poți sări peste ce nu știi și poți reveni oricând din **Setări → Date → Configurare pas cu pas**.

![Bine ai venit](img/pornire-1.jpg)

**Avertizarea.** Șase puncte de citit: program experimental, nu e dispozitiv medical, nu lua decizii medicale după el, nu te baza pe alarmele lui, pe propria răspundere, fără legătură cu producătorii. Fără acordul tău, programul nu merge mai departe. O găsești oricând în **Setări → Date → Avertizare**.

![Avertizarea](img/avertizare.jpg)

**Cum iei insulina.** Stilouri, pompă sau fără insulină. Ecranul se aranjează după răspuns.

![Cum iei insulina](img/pornire-2.jpg)

**De unde citesc glicemia.** Deschide pagina ta Nightscout în browser, apasă pe adresa de sus, apoi `Ctrl + C`. În GlycoGlass apasă **Lipește**. Programul încearcă singur și îți arată pe loc glicemia. Dacă pagina cere o cheie, abia atunci apare locul pentru ea.

![Adresa Nightscout](img/pornire-3.jpg)

Dacă ai pe telefon **xDrip+**, **Glucy / Juggluco** sau **GlucoDataHandler**, alege **Telefonul meu**: laptopul citește direct de acolo, ca un ceas, și fără internet. Pașii sunt pe ecran, iar ghidul întreg e în [CONECTARE.md](CONECTARE.md).

![Telefonul](img/telefon.jpg)

**Cum arată cifrele tale.** 120 (mg/dL, ca în România) sau 6,7 (mmol/L). Tot aici e ținta ta.

![Cifrele și ținta](img/pornire-4.jpg)

**Când te anunț.** Alarmele obișnuite sunt deja puse. Le poți asculta și schimba.

![Alarmele](img/pornire-5.jpg)

**Cine te ajută la nevoie.** Numele și telefonul unui om apropiat. Poți lăsa gol.

![Omul de ajutor](img/pornire-6.jpg)

**Cum vrei să arate laptopul.** Tema și culorile.

![Tema](img/pornire-7.jpg)

**Trei lucruri de ținut minte** și alegerea dacă GlycoGlass pornește de fiecare dată odată cu Windows. Dacă treci înapoi la Windows, laptopul rămâne așa și după repornire, până revii tu.

![Gata](img/pornire-8.jpg)

## 4. Ecranul

![Ecranul principal](img/tema-sticla.jpg)

- **La mijloc e glicemia**: valoarea, săgeata, cât s-a schimbat și de când e. Inelul arată unde ești față de ținta ta. Apasă pe ea și vezi graficul; apasă iar și se închide.
- **Opt butoane rotunde**, patru la stânga și patru la dreapta. Le alegi tu din **Setări → HUD**: Setări, Muzică, Fișiere, Programe, Comenzi, Mesaje, Asistent, Alarme, Azi, Sunet, Blochează, Teme, Windows, Grupuri, Ajutor, Browser sau orice program.
- **Jos**: Birou (iconițele tale), Grupuri și **Ajutor**, roșu.
- **Bara de jos** apare când duci mouse-ul la marginea de jos a ecranului și se ascunde când îl iei. Pe ea sunt insulina activă, ultima doză, timpul în țintă, vârsta senzorului și programele tale. Dacă nu încap toate, du mouse-ul pe „+N” și ies toate.

O valoare mai veche de 10 minute e marcată. După 15 minute e tăiată cu o linie și vine alarma „Fără date”, ca să nu o iei drept nouă.

Orice ai deschis cu o apăsare se închide cu a doua.

### Ghid și Despre, chiar în program

În stânga barei de sus stau două meniuri, în română și în engleză:

- **Ghid**: 48 de întrebări cu răspunsuri scurte, pe grupe, cu căutare. Butonul **Arată-mi** te duce chiar la locul despre care e vorba. Merge și fără internet. Îl găsești și în meniul din clic dreapta pe birou.
- **Despre**: versiunea, ce face programul, ce nu poate, licența și datele tale.

![Ghidul din program](img/ghid.jpg)

![Despre](img/despre.jpg)

**Ghid** nu e același lucru cu butonul roșu **Ajutor**: acela cheamă omul tău sau 112.

## 5. Temele și culorile

Din **Teme** (bara de sus, un buton de pe HUD sau click dreapta). Aranjarea ta rămâne când schimbi tema.

| | |
|---|---|
| ![Sticlă](img/tema-sticla.jpg) **Sticlă** | ![Spațial](img/tema-spatial.jpg) **Spațial**, cu trei panouri de sticlă |
| ![Crăciun](img/tema-craciun.jpg) **Crăciun**, cu ninsoare, luminițe și colind | ![Flori](img/tema-flori.jpg) **Flori**, cu petale și Iris |
| ![Junglă](img/tema-jungla.jpg) **Junglă**, cu licurici | ![Copii](img/tema-copii.jpg) **Copii**, cu Momo, stele și zona verde |
| ![Jucători](img/tema-jucatori.jpg) **Jucători**, cu starea calculatorului și timpul de joc | |

Fiecare temă poate purta alte culori: **ale temei, calde, reci, moderne** (cu scântei), **blânde** sau **alese** de tine cu un cursor. Culorile alese rămân numai la tema pe care ești; celelalte își păstrează culorile lor. Dacă nu îți plac, apasă **Ale temei**. Culorile glicemiei, ale alarmelor și ale butonului roșu nu se schimbă niciodată.

![Culorile](img/culori.jpg)

Tot din Teme alegi fundalul, efectele (fiecare se oprește separat) și dacă numele apare pe ecran. Fundalul ales rămâne numai la tema în care l-ai ales; celelalte și-l păstrează pe al lor. Apasă din nou pe el și revine cel al temei. Efectele se opresc singure la alarmă și pe ecran complet; pe baterie merg mai încet și le poți opri de tot. Din **Iconițe** alegi unul din cele 12 seturi de iconițe sau le lași pe cele originale.

### Spațial

Aici nu e HUD. La mijloc stă panoul cu glicemia și graficul, în stânga **Azi** (insulina activă, ultima doză, senzorul, muzica, media zilei), iar în dreapta **Centrul de comandă**. Butoanele care stau de obicei în jurul glicemiei sunt într-o bară mică dedesubt, cu numele scris sub fiecare și cu **Ajutor** roșu la capăt. Docul trece în stânga; când schimbi tema, revine unde era.

### Crăciun: ninsoarea și clopoțelul

Când alegi tema sau deschizi laptopul cu ea pusă, începe să ningă și pornește „O, brad frumos”. În dreapta sus atârnă **clopoțelul auriu**: cât cântă, se leagănă. Îl apeși și tace; îl apeși iar și cântă.

![Clopoțelul](img/colind.jpg)

- Cât cântă, clopoțelul stă și peste ferestre, mai mic, ca să poți opri muzica oricând. Când tace, stă pe birou.
- Îl poți trage cu mouse-ul oriunde de-a lungul marginii de sus.
- Click dreapta pe el: de câte ori cântă (o dată, de trei ori sau mereu), dacă pornește singur și dacă rămâne pe birou. Volumul se schimbă din **Setări → Teme**.

Muzica tace imediat la o alarmă sau când pornești un film pe tot ecranul și nu începe peste altă muzică.

### Barele de sus

La Copii, Flori, Crăciun și Jucători, bara de sus și notch-ul poartă haina temei. Cifrele rămân la fel de citețe.

![Barele de sus](img/bare-sus.jpg)

## 6. Alarmele

| Alarma | Pornește la | Se poate schimba |
|---|---|---|
| Foarte scăzută | sub 54 | da |
| Scăzută | sub 70 | da |
| Scade repede | 2 mg/dL pe minut, spre o valoare mică | da |
| Urcă repede | 3 mg/dL pe minut, spre o valoare mare | da |
| Ridicată | peste 250 | da |
| Foarte ridicată | peste 300 | da |
| Fără date | 15 minute | da |

![Alarma](img/alarma.jpg)

Alarmele vin **în trepte**, după cât de grave sunt:

| Treapta | Când | Ce se vede și ce se aude |
|---|---|---|
| Atenție | începe să scadă sau să urce repede, ridicată, fără date | cartonaș sus, margine galbenă subțire (gri la „fără date”), un sunet scurt la 5 minute |
| Importantă | scăzută, foarte ridicată, cădere bruscă | cartonaș sus, margine lată care clipește, roșie sau portocalie, sunet care se repetă |
| Gravă | foarte scăzută; scăzută fără răspuns de 5 minute; foarte ridicată fără răspuns de 15 | **tot ecranul**, cu glicemia mare în mijloc, peste joc sau lucru, până răspunzi |

![Alarma pe tot ecranul](img/alarma-ecran.jpg)

Alegi în **Setări → Alarme → Cât de tare te anunț**: *Blând* (cartonaș, marginea după un minut, sunetul după două), *În trepte* sau *Insistent* (tot ecranul la orice alarmă importantă). Butonul **Probează** îți arată pe loc cum e, cu valori inventate.

Dacă jocul ascunde mouse-ul, `Ctrl + Alt + A` amână alarma de pe tot ecranul. La unele jocuri vechi, pornite în modul „ecran complet exclusiv”, Windows nu lasă nicio fereastră deasupra: atunci auzi sunetul, dar nu vezi alarma. Alege în joc „fereastră fără margini”.

Alarma arată și sună **la fel în toate temele**. O poți amâna; cea foarte scăzută, cel mult 15 minute. Dacă vrei să oprești de tot „Foarte scăzută”, programul te întreabă încă o dată.

**Telefonul sună, laptopul doar arată.** Cât glicemia vine direct de la telefon, alarma lui se aude deja, așa că poți opri sunetul laptopului: rămân marginea colorată și cartonașul. Din **Setări → Alarme**; e oprit din start. Laptopul sună totuși la „Foarte scăzută” și la „Fără date”. **Când glicemia vine din Nightscout, laptopul sună mereu**, chiar dacă opțiunea e pornită.

**Câți carbohidrați la glicemie mică.** Cantitatea o stabilești cu medicul și o pui o dată în **Setări → Alarme → Carbohidrați**. La adulți sunt de obicei 15 g; la pompele automate, de obicei 5–10 g ([ghidul ADA 2026](https://pmc.ncbi.nlm.nih.gov/articles/PMC12690178)); la copii o spune medicul. Dacă nu ai pus nimic, programul îți amintește doar să iei cât ai stabilit.

**La glicemie foarte mare**, cartonașul îți amintește de cetone și când să ceri ajutor. Nu spune nimic despre doze.

La glicemie mică te ajută cu pașii cunoscuți: carbohidrați rapizi, așteaptă 15 minute, verifică din nou. „Gata” apare numai după o valoare măsurată la sfârșitul celor 15 minute și numai cu alarma stinsă; altfel scrie „Aștept o valoare nouă”.

**Estimarea „15′”** arată unde ar ajunge glicemia peste 15 minute dacă ar merge la fel ca până acum. E un calcul simplu, experimental: nu știe de mâncare, insulină sau mișcare. Când valoarea e veche, când cifrele sunt împrăștiate sau când tocmai s-a schimbat sensul, scrie „–” în loc să ghicească.

## 7. Butonul Ajutor

Butonul roșu e în toate temele; la Copii e unul mare. Merge și cu `Ctrl + Alt + H`.

![Ajutor](img/ajutor.jpg)

- **Trimite mesajul.** Pleacă după cinci secunde, ca să îl poți opri dacă ai greșit. Omul tău primește: glicemia și ora ei, insulina activă, carbohidrații notați, locul (laptop sau calculatorul de acasă, ori ce scrii tu) și adresa, dacă ai pus-o.
- **WhatsApp** și **Sună la telefon** deschid aplicațiile de pe laptop, cu mesajul gata scris.
- **Fă zgomot** sună tare, ca să te audă cineva din casă.
- **112.** Programul **nu poate suna singur la 112** și nu trimite nimic acolo: apelul se face de la un telefon. Butonul deschide apelul pe telefonul legat de laptop, iar ecranul îți arată ce să spui.

### Cum pleacă mesajul singur

În **Ajutor → Cui și cum se trimite** alegi persoana (părinte, tutore sau oricine vrei tu) și o cale, apoi pornești acordul. **Pentru un copil, acordul îl dă părintele sau tutorele**, nu copilul; în tema Copii, textul e scris pentru ei. Programul nu poate verifica cine apasă.

- **Notificare (ntfy)**: gratuit, fără cont. Omul tău de ajutor poate avea **Android sau iPhone**.
  1. Tu apeși **Copiază invitația** și i-o trimiți, de pildă pe WhatsApp. În ea sunt linkurile și numele canalului tău.
  2. El își pune aplicația **ntfy**, din [Google Play](https://play.google.com/store/apps/details?id=io.heckel.ntfy) sau din [App Store](https://apps.apple.com/app/ntfy/id1625396347), apasă „+”, lipește numele din invitație și dă voie la notificări.
  3. Tu apeși **Trimite un mesaj de probă** și verificați împreună că a ajuns.

  ntfy e o aplicație a altcuiva, cu [cod public](https://github.com/binwiederhier/ntfy). Numele canalului e ca o parolă: cine îl are poate citi mesajele. „Cod nou” face altul.
- **Telegram**: prin botul tău. Programul îți arată numele persoanei găsite; verifică să fie cea bună.
- **Serviciul meu**: orice adresă a ta care primește mesaje.

Dacă pornești și **„Trimite și când nu răspund la alarmă”**: la o glicemie mică la care nu răspunde nimeni, pleacă cel mult trei mesaje, la câte un sfert de oră. Dacă unul nu ajunge, programul încearcă din nou după un minut, apoi mai rar. Mesajul „a trecut” pleacă numai când alarma s-a stins și au venit două valori bune, noi, la cel puțin 4 minute una de alta. Funcția e experimentală: mesajul poate întârzia sau poate să nu ajungă.

![Cui se trimite](img/ajutor-setari.jpg)

Dacă pornești și **„Trimite și când nu răspund la alarmă”**, la glicemie mică fără răspuns mesajul pleacă singur după câte minute alegi, de cel mult trei ori, apoi anunță și când a trecut. Trimite întâi un **mesaj de probă**.

Mesajul are nevoie de internet și de laptopul pornit. Nu te baza numai pe el.

## 8. Asistentul și browserul

Butonul se numește **Asistent**; îi pui alt nume din setări, dacă vrei. Prima dată te întreabă cum vrei să răspundă:

![Asistentul](img/asistent.jpg)

- **Modul AI de la Google**: gratuit, fără cont, în română.
- **Duck.ai**: gratuit, fără cont. Pagina e în engleză; întrebarea ta e deja copiată, o lipești cu `Ctrl + V`.
- **Doar căutare pe Google**: fără AI.
- **Cheia mea**: un model de pe laptop (Ollama, LM Studio) sau din cloud (OpenAI, Claude și altele). Răspunde chiar în fereastră. Cheia stă în seiful Windows.
- **Pagina mea de pe laptop**: asistentul tău propriu.

Dacă vrei două butoane separate, pune **Browser** pe HUD.

AI-ul poate greși. **Nu îl întreba de doze.** Glicemia ta nu îi este trimisă.

## 9. Grupurile

Un buton pentru grupurile tale de diabet, cel mult zece. Apeși și intri. Vin puse gata „CGM pentru Diabet” și „Noi și diabetul (tip 1)”; le poți scoate sau adăuga altele, de pe Facebook sau de oriunde.

![Grupurile](img/grupuri.jpg)

## 10. Pentru copii

![Tema Copii](img/tema-copii.jpg)

![Momo răspunde](img/momo.jpg)

- **Momo răspunde copilului.** Apeși pe maimuță, pe **Întreabă-mă ceva** sau pe butonul MOMO și alegi o întrebare: ce e glicemia, de ce am diabet, pot să mănânc dulciuri, mi-e teamă, spune-mi o glumă. Copilul poate și să scrie. Dacă nu știe încă să citească, Momo îi **citește cu voce** (are nevoie de vocea română din Windows).
- Răspunsurile lui Momo sunt scrise de noi și stau pe laptop: **merg fără internet și nimic nu pleacă**. Nu spune doze și nu spune copilului ce să ia. La „mă simt rău”, „amețesc”, „tremur” și altele la fel, trimite imediat la un adult.
- Ce nu știe Momo se întreabă **cu un adult alături**, din „Întreabă cu un adult”.
- **Cinci stele** pe zi, pentru lucrurile alese de voi (glicemia, gustarea, mâini curate, apă, mișcare). Nu depind de glicemie: copilul nu e certat pentru o cifră. **Copilul nu și le poate da singur:** apasă pe stea ca s-o ceară, iar un adult o dă, din „Cheamă un adult”.
- **Zona verde** arată simplu unde e glicemia.
- **Butonul mare roșu** spune întâi „Spune-i acum unui adult”.

Din **Setări → Teme → Copii** alegi ora gustării, pe cine cheamă și telefonul.

### Stelele și codul adultului

![Stelele, pentru adult](img/stele.jpg)

1. Prima dată, adultul alege un cod de patru cifre. Alege-l tu, înainte să ajungă la el copilul.
2. Copilul apasă pe o stea după ce a făcut lucrul. Steaua așteaptă.
3. Adultul deschide panoul cu codul și apasă **Dă steaua**.

Stelele se strâng de la o zi la alta, cu medalii la 10, 25, 50, 100. După cinci coduri greșite panoul se închide un minut. Dacă uiți codul, apeși **Am uitat codul** și poți alege altul după 24 de ore. Codul stă în seiful Windows.

E o încuietoare pentru copii, nu un seif: cine umblă în fișierele laptopului o poate ocoli.

## 11. Iris și mementourile

### Flori: melodia liniștită

În dreapta sus atârnă o **floare cu fundă**. O apeși și cântă „Grădina liniștită”, o melodie lentă, compusă de noi; o apeși iar și tace. Cât cântă, floarea se leagănă.

![Tema Flori](img/flori-melodie.jpg)

- Melodia **tace singură la orice alarmă** și pe tot ecranul.
- Clic dreapta pe floare: de câte ori se repetă, dacă pornește odată cu tema (oprit din start) și dacă floarea se vede. Volumul e în **Setări → Teme**.
- E făcută ca să fie plăcută. Nu tratează nimic.

### Iris, la tema Flori

![Iris](img/iris.jpg)

Apeși pe butonul **IRIS** de pe HUD. Are 16 cartonașe, în cinci grupe: ciclul, sarcina, menopauza, intim, inimă și suflet. Poți căuta cu un cuvânt, iar difuzorul citește răspunsul cu voce.

- Cartonașele sunt scrise de noi după surse oficiale, trecute pe fiecare: NHS, CDC și Diabetes UK.
- Stau pe laptop: **ce cauți nu pleacă nicăieri**.
- Nu spun doze. Caseta colorată spune când mergi la medic; cea roșie, când e urgent.

### Mementourile, în toate temele

![Mementourile](img/mementouri.jpg)

Le găsești în meniul GlycoGlass de sus → **Mementouri**. **Sunt oprite până le pornești tu**, iar fiecare are butonul lui: apă, mișcare, picioare, locul injecției, ceva dulce la tine, somn, controale, cum te simți. „Cele potrivite temei mele” alege pentru tine.

Tac la alarmă, când glicemia e mică, în joc și pe tot ecranul. Între două mementouri trec cel puțin 30 de minute.

## 12. Pentru jucători

**Starea calculatorului, sus.** În tema Jucători, sub bara din mijloc stă un rând subțire: procesor (CPU), placă video (GPU), memorie (RAM) și cât loc liber are discul. În jocul pe tot ecranul, aceleași cifre și bateria apar în banda mică de sus, lângă glicemie. Mouse-ul trece prin ea și nu punem nimic în joc. Galben înseamnă aproape plin sau baterie puțină.

![Starea calculatorului](img/stare-jucatori.jpg)

Se oprește din **Setări → Teme → Jucători**. Unele jocuri nu lasă nicio fereastră să apară peste ele; pornește-le în modul „fereastră fără margini”.

![Alege jocurile](img/jocuri.jpg)

- **Sistem**: procesor, memorie, placă video.
- **Înainte de meci**: glicemia, gustarea, apa, senzorul.
- **Pornește jocul**: prima dată alegi jocurile sau magazinul lor; apoi pornește direct.
- **Timp de joc** și pauze la intervalul ales.
- **Banda mică**: în joc, pe tot ecranul, glicemia rămâne într-un colț. Unele jocuri în modul „exclusiv” o pot ascunde; alege „fereastră fără margini”.

## 13. Bara, notch-ul, programele și fișierele

- **Barele** de sus și de jos apar împreună când duci mouse-ul la marginea de sus sau de jos și se ascund imediat ce îl iei. La pornire se arată singure 5 secunde. Dacă le vrei altfel, alege din **Setări → Bară → Când stă bara la vedere**: „Mereu”, „Când nu e acoperită” sau „Numai la mouse”. Bara poate sta pe orice latură.
- **Oprirea calculatorului**: butonul ⏻ din colțul din dreapta sus, lângă ceas. De acolo îl pui în repaus, îl repornești, îl oprești, îl blochezi sau ieși din cont, fără să treci prin Windows. Înainte de repornire și oprire te întreabă o dată. Cât calculatorul doarme sau e oprit, alarmele de pe el nu merg: lasă-le pornite pe cele ale telefonului.
- **Notch-ul** de sus arată glicemia, estimarea peste 15 minute („15′: 130”), ora, bateria și muzica. Ce apare alegi din **Setări → Notch**. Vii cu mouse-ul și se deschide: Acum, Raft (ții fișiere la îndemână), Copiate, Azi, Control. Când o pagină ocupă tot ecranul, se micșorează și rămân glicemia, estimarea, bateria și ceasul. La un calculator de birou, bateria nu apare nicăieri.

![Notch-ul](img/notch.jpg)

- **Centrul de comandă**: Wi-Fi, Bluetooth, lumină, sunet, notificări. Înainte să oprească Wi-Fi te întreabă, fiindcă fără internet nu mai vine glicemia.
- **Programele**: `Alt + Spațiu`. Scrii și caută; scrii un calcul și îl face.

- **Fișierele** au fereastra lor, cu previzualizare la tasta Space.
- **Biroul** rămâne curat. Iconițele tale sunt sub butonul **Birou**; niciuna nu se șterge și nu se mută.
- **Celelalte programe** primesc butoane rotunde colorate, în dreapta, fiecare fereastră pe ale ei. Se opresc din Setări → Aspect. Interiorul ferestrelor rămâne al programului lor: nu punem nimic în ele.
- **Mod discret**: ascunde cifrele când e cineva lângă tine.

### Glicemia direct de la telefon

Merge cu xDrip+, Glucy, Juggluco și GlucoDataHandler, pe orice telefon Android. Apasă **Conectare** (pe HUD, în bara de sus sau în meniul din clic dreapta) și urmează cei patru pași de pe ecran:

1. **Aplicația** de pe telefon.
2. **Serverul ei**: ce pornești și ce oprești, cu un telefon desenat alături.
3. **Legătura**: Bluetooth, același Wi-Fi, hotspot sau cablu USB.
4. **Caut**: programul găsește singur telefonul și îți arată glicemia.

A doua apăsare pe **Conectare** închide ecranul. Butonul se poate scoate din **Setări → Date**.

**Ghidul întreg**, cu fiecare aplicație, fiecare marcă de telefon și ce faci dacă nu merge: [CONECTARE.md](CONECTARE.md).

- Poți avea și Nightscout, și telefonul. Programul citește de unde vine valoarea mai nouă; dacă pică internetul, trece singur pe telefon și revine singur.
- Telefonul dă glicemia și, dacă aplicația o știe, insulina activă. Vârsta senzorului și ultima doză vin numai din Nightscout.
- Dacă aplicația de pe telefon ia glicemia din Nightscout, telefonul are nevoie de internetul lui.
- Legătura cu telefonul nu e criptată de aplicațiile de pe telefon. Prin Bluetooth o criptează Bluetooth; pe Wi-Fi folosește numai rețeaua ta de acasă, niciodată una publică, și pune o cheie în aplicație.

### Meniul din clic dreapta

Clic dreapta pe birou sau pe un widget deschide meniul GlycoGlass, desenat după temă: sticlă, zăpadă și beculețe, petale, frunze, ursuleț sau neon. De acolo schimbi fundalul și tema, apeși **Conectare** sau **Cer ajutor**.

![Meniurile temelor](img/meniuri.jpg)

Vrei meniul obișnuit? Alege **Meniul Windows** din el. Ca să rămână mereu cel din Windows, oprește **Meniul GlycoGlass la clic dreapta** din **Setări → Iconițe**. Fișierele trase cu mouse-ul pe birou se copiază acolo.

### Fundalul tău

Clic dreapta → **Schimbă fundalul** → **Adaugă poze**. Alegi una sau mai multe poze de pe laptop, cel mult 11. Poza se pune numai la tema de acum; pornește **La toate temele** dacă o vrei peste tot. **Fundalul temei** îl aduce înapoi pe cel desenat de noi, iar **Cel din Windows** pe al tău de dinainte.

![Fundalul tău](img/fundal.jpg)

Programul păstrează o copie a pozei, fără locul și data scrise în ea. Originalul nu se atinge, iar copia se șterge cu X. Nimic nu pleacă de pe laptop.

## 14. Înapoi la Windows și din nou la GlycoGlass

**„Ieșire” nu oprește alarmele.** Te întreabă ce vrei: **Lasă alarmele în fundal** (ecranul Windows obișnuit; alarmele, mesajul de ajutor și `Ctrl + Alt + H` merg mai departe) sau **Oprește tot**. Cât ești în Windows, lângă ceas stă o iconiță cu glicemia ta. O apăsare te aduce înapoi; click dreapta îți dă Ajutor, setările alarmelor și oprirea.

![Ieșirea](img/iesire.jpg)

**Spre Windows:** `Ctrl + Alt + B` sau „Treci la Windows”. Bara, iconițele și fundalul revin exact cum erau. Alarmele merg mai departe. Alegerea ține și după repornire.

**Spre GlycoGlass**, oricare din trei:

1. apasă pe butonul mic cu glicemia, lăsat în colțul ecranului;
2. `Ctrl + Alt + B`;
3. deschide din nou GlycoGlass, din meniul Start sau de pe birou.

Dacă ai închis programul de tot, îl pornești din meniul Start.

## 15. Datele tale

**Setări → Date → Datele mele** îți arată ce se ține pe laptop, ce pleacă și spre cine. De acolo salvezi o copie, ștergi glicemiile sau ștergi tot.

![Datele mele](img/date.jpg)

Pe scurt: fără cont, fără statistici, fără reclame, nimic trimis autorilor. Lista completă e în [CONFIDENTIALITATE.md](CONFIDENTIALITATE.md).

## 16. Dezinstalarea

**Setări Windows → Aplicații → Aplicații instalate → GlycoGlass → Dezinstalare.** Programul se închide, Windows revine cum era, iar tu alegi dacă datele rămân sau se șterg.

![Dezinstalarea](img/dezinstalare.jpg)

## 17. Tastele

| Taste | Ce fac |
|---|---|
| `Ctrl + Alt + H` | Ajutor |
| `Ctrl + Alt + B` | Windows ↔ GlycoGlass |
| `Ctrl + Alt + G` | aduce HUD-ul peste ferestre (la Spațial, graficul) |
| `Ctrl + Alt + A` | amână alarma care a luat tot ecranul |
| `Alt + Spațiu` | Programe |
| `Alt + `` ` `` ` | comută ferestrele |
| `Esc` | închide panoul deschis |

Tasta Windows și `Alt + Tab` rămân ale Windows-ului.

## 18. Dacă ceva nu merge

- **Nu apare glicemia.** Apasă pe mijlocul inelului sau intră în Setări → Date → Încearcă. Mesajul spune ce nu e bine: internetul, adresa sau cheia.
- **„Fără date”.** Verifică senzorul, telefonul și pagina Nightscout.
- **„Nu ajung la telefon”** sau laptopul nu îl găsește. Vezi tabelul din [CONECTARE.md](CONECTARE.md#dacă-nu-merge). Cel mai des, ecranul Bluetooth de pe telefon era închis sau serverul din aplicație era oprit.
- **„Ceas greșit”.** Ora laptopului diferă de cea a serverului Nightscout. Programul corectează singur vechimea valorilor, dar potrivește ora din Windows: Setări → Oră și limbă → Sincronizează acum.
- **Alarma nu se aude.** Verifică volumul laptopului și căștile. Programul scrie „Fără sunet” dacă boxele sunt oprite.
- **Am legat laptopul la alt monitor.** Panourile se așază singure pentru ecranul nou. Când revii la cel vechi, revin exact cum erau.
- **Nu văd barele.** Du mouse-ul până la marginea de sus sau de jos a ecranului și ține-l o clipă acolo.
- **Barele rămân pe ecran.** Mută mouse-ul în mijlocul ecranului. Dacă tot nu se ascund, alege „Numai la mouse” din **Setări → Bară**.
- **Vreau de la capăt.** Setări → Date → Configurare pas cu pas.
- **Vreau altă limbă.** Setări → Date → Limba. Programul se repornește singur, în câteva secunde.
- **Laptopul merge greu.** GlycoGlass folosește sub 30 MB de memorie; cel mai puțin, temele Sticlă, Flori, Crăciun, Junglă și Copii. Dacă ai un laptop slab, oprește efectele din Teme. Cifrele măsurate sunt în [pagina principală](README.md#cât-consumă).
- **S-a blocat ceva.** Un al doilea program îl păzește pe primul, îl repornește și pune bara Windows la loc.
