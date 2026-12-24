# GlycoGlass și normele europene pentru dispozitive medicale

Pe scurt: **GlycoGlass nu este certificat ca dispozitiv medical și nu are marcaj CE.** Folosește-l ca pe un al doilea ecran. Alarmele de bază rămân cele ale senzorului, ale telefonului și ale pompei.

## Ce face și ce nu face

- Arată glicemia citită din Nightscout sau din aplicația de pe telefon, trendul, timpul în țintă și insulina activă calculată acolo.
- Sună la pragurile alese de tine, în trepte; la cele grave ocupă tot ecranul.
- **Nu calculează și nu recomandă doze.** Nici asistentul nu are voie, iar programul îi spune asta.
- Nu comandă pompa și nu scrie nimic în Nightscout.

Nu te poate anunța când laptopul e închis, adormit, fără internet sau fără sunet.

## Ce spune regulamentul

Am citit textul regulamentului (UE) 2017/745 (MDR), așa cum e citat în ghidul oficial [MDCG 2019-11 rev. 1](https://health.ec.europa.eu/document/download/b45335c5-1679-4c71-a91c-fc7a4d37f12b_en), iunie 2025:

- E dispozitiv medical și un program făcut pentru „monitorizarea” unei boli (art. 2 pct. 1).
- Un program care **doar transferă și afișează** date pentru urmărire, fără să le interpreteze, nu este dispozitiv medical. **Alertele la praguri** pot schimba asta (anexa ghidului, sistemele de telemedicină).
- „A software module **generating alarms** based on the monitoring” unor parametri ai pacientului este dispozitiv medical (aceeași anexă).
- După regula 11, un astfel de program ar fi de clasă **IIa** sau **IIb**. Pentru amândouă e nevoie de un organism notificat, nu ajunge o declarație proprie.

**Concluzia noastră, spusă drept:** pentru că are alarme, GlycoGlass ar fi foarte probabil considerat dispozitiv medical dacă ar fi pus pe piață. O frază de tipul „nu e aparat medical” nu schimbă singură lucrul acesta, fiindcă scopul se judecă după ce face programul și cum e prezentat.

## Ce înseamnă asta practic

- **Pentru tine, acasă:** programul e un proiect personal, folosit pe răspunderea ta.
- **Codul e public**, ca proiect experimental, gratuit și cu cod deschis, făcut de voluntari. **Nu am cerut încă părerea unui specialist în MDR sau a Agenției Naționale a Medicamentului și a Dispozitivelor Medicale (ANMDMR)**, deci încadrarea rămâne nelămurită. Întrebarea exactă: un program gratuit, cu cod deschis, fără activitate comercială, este „pus la dispoziție pe piață”? Dacă răspunsul cere schimbări, le facem.
- Nu am găsit un răspuns oficial la această întrebare și nu îl ghicim.
- xDrip+ și Juggluco există de mulți ani, cu avertizări asemănătoare cu [a noastră](AVERTIZARE.md). Nu am găsit însă nicio încadrare oficială pentru ele, deci existența lor nu dovedește că un astfel de program e în regulă.

## Ce am făcut deja, în spiritul normelor

| Risc | Ce face programul |
|---|---|
| Valoare veche luată drept nouă | avertizare la 10 minute, tăiată la 15, alarmă „Fără date”; vechimea se judecă după ora serverului, nu după ceasul laptopului, iar o valoare cu dată din viitor e ignorată |
| Mesaj de ajutor trimis aiurea | cel mult trei chemări la o glicemie mică; „a trecut” pleacă numai cu alarma stinsă și cu două valori noi, bune, la cel puțin 4 minute una de alta |
| Estimare greșită | dispare când valoarea e veche, când cifrele sunt împrăștiate sau când tocmai s-a schimbat sensul |
| Alarmă care nu se aude | arată și sună la fel în toate temele, peste orice fereastră; un al doilea program îl păzește pe primul și îl repornește |
| Alarmă oprită din greșeală | oprirea alarmei „Foarte scăzută” cere confirmare |
| Culoarea nu se distinge | starea are mereu și text sau săgeată; paletele de culori nu ating culorile glicemiei și ale alarmelor |
| Date stricate de la server | zeci de mii de răspunsuri stricate la întâmplare, date fiecărui cititor, fără căderi |
| Informație greșită în cartonașe | textele lui Iris și mementourile urmează pagini oficiale (NHS, CDC, NIDDK, Diabetes UK), cu sursa și anul pe fiecare cartonaș; nu conțin doze, iar semnele grave trimit la medic sau la 112. **Nu au fost verificate de un medic** |
| Sfat greșit de la asistent | avertizare permanentă; nu primește glicemia; nu are voie să dea doze |

## Sursele textelor despre sănătate

Citite pe 23 decembrie 2026:

- Ciclul și glicemia: [Diabetes UK](https://www.diabetes.org.uk/living-with-diabetes/life-with-diabetes/periods)
- Menopauza: [Diabetes UK](https://www.diabetes.org.uk/living-with-diabetes/life-with-diabetes/menopause)
- Sarcina: [NHS](https://www.nhs.uk/pregnancy/related-conditions/existing-health-conditions/diabetes/); după diabet gestațional: [NHS](https://www.nhs.uk/conditions/gestational-diabetes/treatment/)
- Candidoza și infecțiile urinare: [NHS](https://www.nhs.uk/conditions/thrush-in-men-and-women/), [NHS](https://www.nhs.uk/conditions/urinary-tract-infections-utis/)
- Femeile și diabetul: [CDC](https://www.cdc.gov/diabetes/risk-factors/diabetes-and-women-1.html); oboseala de diabet: [CDC](https://www.cdc.gov/diabetes/living-with/mental-health.html)
- Controalele și picioarele: [CDC](https://www.cdc.gov/diabetes/treatment/your-diabetes-care-schedule.html), [CDC](https://www.cdc.gov/diabetes/diabetes-complications/diabetes-and-your-feet.html), [Diabetes UK](https://www.diabetes.org.uk/guide-to-diabetes/managing-your-diabetes/15-healthcare-essentials/what-are-the-15-healthcare-essentials)
- Mișcarea și pauzele de la stat jos: [Diabetes UK](https://www.diabetes.org.uk/living-with-diabetes/exercise); apa: [CDC](https://www.cdc.gov/healthy-weight-growth/water-healthy-drinks/index.html); somnul: [NIDDK](https://www.niddk.nih.gov/health-information/diabetes/overview/managing-diabetes)
- Ceva dulce la tine: [NHS](https://www.nhs.uk/conditions/low-blood-sugar-hypoglycaemia/); locul injecției: [Diabetes UK](https://www.diabetes.org.uk/guide-to-diabetes/managing-your-diabetes/treating-your-diabetes/insulin/injecting)

Documentul acesta nu este consultanță juridică sau medicală.
