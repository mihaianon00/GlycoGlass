// SPDX-License-Identifier: GPL-3.0-only
#include "core/iris.h"
#include "core/language.h"
#include "core/plain_words.h"
#include <algorithm>
const std::vector<IrisCard>& iris_cards() {
  static const std::vector<IrisCard> v{
    {0, T(L"De ce se schimbă glicemia în jurul ciclului?", L"Why does glucose change around my period?"),
     T(L"La unele femei glicemia se schimbă de-a lungul ciclului, la altele aproape deloc. Unele o văd mai mare cu câteva zile înainte de menstruație și mai mică în săptămâna de după.", L"For some women glucose changes along the cycle, for others hardly at all. Some see it higher a few days before the period and lower in the week after it."),
     T(L"Dacă în anumite zile din lună glicemia e greu de ținut, arată-i echipei tale cifrele.", L"If glucose is hard to manage on certain days of the month, show your team the figures."), L"Diabetes UK, 2026", false, {"ciclu", "menstruati", "period", "cycle"}},
    {0, T(L"Cum văd dacă mi se întâmplă și mie?", L"How do I see if it happens to me?"),
     T(L"Notează câteva luni la rând zilele de menstruație și uită-te la glicemii în aceleași zile. Un tipar se vede abia după câteva cicluri. Pe notițele tale medicul poate lucra.", L"For a few months, note your period days and look at your glucose on the same days. A pattern shows only after several cycles. Your doctor can work with your notes."),
     L"", L"Diabetes UK, 2026", false, {"tipar", "notez", "pattern", "track"}},
    {0, T(L"Crampe, pofte și zile proaste", L"Cramps, cravings and bad days"),
     T(L"Crampele, balonarea, oboseala, iritarea și poftele sunt obișnuite înainte și în timpul menstruației. Mișcarea ușoară poate ajuta.", L"Cramps, bloating, tiredness, irritability and cravings are common before and during a period. Gentle movement can help."),
     T(L"Mergi la medic dacă sângerezi mult, durerea e puternică sau ciclul e foarte neregulat.", L"See a doctor if you bleed a lot, the pain is strong or your periods are very irregular."), L"Diabetes UK, 2026", false, {"cramp", "poft", "iritat", "balonat", "crav", "bloat", "mood", "neregulat", "irregular"}},
    {1, T(L"Vreau un copil. Cu ce încep?", L"I want a baby. Where do I start?"),
     T(L"Vorbește cu medicul înainte de a încerca. Se pregătesc din timp glicemia, medicamentele pe care le iei și acidul folic, care la diabet se dă pe rețetă. Folosește contracepție până când echipa ta spune că e momentul.", L"Talk to your doctor before you try. Glucose, the medicines you take and folic acid, which with diabetes is given on prescription, are prepared in advance. Use contraception until your team says the time is right."),
     T(L"Ai rămas însărcinată fără să plănuiești? Sună-ți medicul cât mai repede.", L"Pregnant without planning it? Call your doctor as soon as you can."), L"NHS, 2024", false, {"copil", "insarcinat", "sarcin", "gravid", "baby", "pregnan", "folic", "conceiv"}},
    {1, T(L"De ce contează glicemia înainte?", L"Why does glucose matter before pregnancy?"),
     T(L"O glicemie aproape de țintă înainte și în timpul sarcinii scade riscurile pentru tine și pentru copil. Medicul îți spune ce valoare de HbA1c e bună pentru tine.", L"Glucose close to target before and during pregnancy lowers the risks for you and the baby. Your doctor tells you which HbA1c value is right for you."),
     L"", L"NHS, 2024 · CDC, 2024", false, {"hba1c", "risc", "risk"}},
    {1, T(L"Ce se verifică mai des în sarcină?", L"What is checked more often in pregnancy?"),
     T(L"Glicemia se măsoară mai des, iar ochii se controlează și în timpul sarcinii. Nevoia de insulină se poate schimba mult; schimbările le face numai echipa ta.", L"Glucose is measured more often, and eyes are checked during pregnancy too. The need for insulin can change a lot; only your team makes the changes."),
     T(L"Diabet de tip 1 și glicemie mare, vărsături sau diaree? Verifică cetonele cum ai fost învățată și sună-ți echipa imediat.", L"Type 1 diabetes with high glucose, vomiting or diarrhoea? Check ketones as you were taught and call your team at once."), L"NHS, 2024", true, {"cetone", "ketone", "analize sarcina", "scan"}},
    {1, T(L"Am avut diabet gestațional", L"I had gestational diabetes"),
     T(L"Se face un test de sânge la 6–13 săptămâni după naștere. Dacă iese bine, se repetă în fiecare an, fiindcă riscul de diabet de tip 2 rămâne mai mare.", L"A blood test is done 6–13 weeks after birth. If it is fine, it is repeated every year, because the risk of type 2 diabetes stays higher."),
     T(L"Sete mare sau urinare deasă? Nu aștepta următorul test.", L"Very thirsty or peeing often? Don't wait for the next test."), L"NHS", false, {"gestational", "nascut", "nastere", "birth"}},
    {2, T(L"Ce face menopauza cu glicemia?", L"What does menopause do to glucose?"),
     T(L"Când scad hormonii, glicemia poate urca sau poate sări fără un motiv clar. Nu ai greșit nimic. Uneori tratamentul trebuie revăzut împreună cu medicul.", L"When hormones fall, glucose may rise or jump for no clear reason. You did nothing wrong. Sometimes the treatment needs a review with your doctor."),
     L"", L"Diabetes UK · CDC, 2024", false, {"menopauz", "hormon", "menopause"}},
    {2, T(L"Bufeu sau hipoglicemie?", L"Hot flush or low glucose?"),
     T(L"Transpirația și palpitațiile seamănă între ele. Nu ghici: măsoară glicemia înainte de a trata. Dacă nu poți măsura, urmează planul tău pentru glicemie mică.", L"Sweating and a racing heart look alike. Don't guess: measure your glucose before you treat it. If you can't measure, follow your plan for low glucose."),
     L"", L"Diabetes UK", false, {"bufeu", "bufeuri", "transpir", "palpit", "flush", "sweat", "hypo"}},
    {2, T(L"Tratamentul hormonal și diabetul", L"Hormone treatment and diabetes"),
     T(L"Pentru multe femei ajută și este sigur, dar poate schimba glicemia. Hotărăști împreună cu medicul. Întreabă cât de des să te verifici.", L"For many women it helps and is safe, but it can change glucose. You decide with your doctor. Ask how often to check."),
     L"", L"Diabetes UK", false, {"tratament hormonal", "substitutie", "hrt", "hormone t"}},
    {3, T(L"Mâncărime și secreții albe", L"Itching and white discharge"),
     T(L"Poate fi candidoză, mai frecventă când glicemia e mare. De obicei se tratează ușor. Ajută glicemia aproape de țintă, lenjeria de bumbac și spălatul fără săpun parfumat.", L"It may be thrush, more common when glucose is high. It is usually easy to treat. Glucose near target, cotton underwear and washing without scented soap help."),
     T(L"Mergi la medic dacă e prima dată, dacă revine, nu trece sau ești însărcinată. Cu diabet, mai bine mai devreme.", L"See a doctor if it's the first time, it comes back, doesn't clear or you are pregnant. With diabetes, better sooner."), L"NHS, 2023 · CDC, 2024", false, {"mancarim", "candid", "secreti", "itch", "thrush", "discharge", "yeast"}},
    {3, T(L"Usturime când urinez", L"Burning when I pee"),
     T(L"Poate fi o infecție urinară, mai frecventă când glicemia e mare. Bea apă și nu amâna mersul la toaletă.", L"It may be a urinary infection, more common when glucose is high. Drink water and don't put off going to the toilet."),
     T(L"Cu diabet, sună medicul în aceeași zi. Febră, frisoane, durere sub coaste sau sânge în urină: urgent. Confuzie sau somnolență: 112.", L"With diabetes, call a doctor the same day. Fever, shivering, pain under the ribs or blood in pee: urgent. Confusion or drowsiness: 112."), L"NHS, 2025", true, {"usturim", "urin", "infect", "burning", "pee", "urine", "uti", "cistit", "cystitis"}},
    {3, T(L"Contracepția", L"Contraception"),
     T(L"Sunt multe metode. Când alegi, spune-i medicului că ai diabet. După ce începi una nouă, uită-te mai des la glicemie.", L"There are many methods. When you choose, tell your doctor you have diabetes. After starting a new one, look at your glucose more often."),
     L"", L"CDC, 2024", false, {"contracept", "anticoncept", "pilul", "sterilet", "pill", "iud", "birth control"}},
    {3, T(L"Viața intimă", L"Intimacy"),
     T(L"Diabetul poate scădea dorința sau poate da uscăciune și durere. Nu e rușine și există soluții: întreabă medicul.", L"Diabetes can lower desire or cause dryness and pain. There is no shame in it and there are solutions: ask your doctor."),
     L"", L"CDC, 2024", false, {"intim", "sex", "dorint", "uscaciun", "desire", "dryness"}},
    {4, T(L"Inima mea", L"My heart"),
     T(L"La femeile cu diabet riscul de boli de inimă e mai mare și crește după menopauză. Ajută mișcarea, tensiunea și colesterolul verificate și viața fără fumat.", L"Women with diabetes have a higher risk of heart disease, and it grows after menopause. Moving, checked blood pressure and cholesterol, and not smoking help."),
     T(L"Durere sau apăsare în piept, lipsă de aer, transpirații reci: sună la 112.", L"Pain or pressure in the chest, short breath, cold sweat: call 112."), L"CDC, 2024 · Diabetes UK", true, {"inima", "tensiune", "colesterol", "piept", "heart", "chest", "cholesterol"}},
    {4, T(L"Am obosit de diabet", L"I'm tired of diabetes"),
     T(L"E foarte frecvent: între o treime și jumătate dintre oameni trec prin asta. Alege un singur lucru mic de făcut și spune-i cuiva din echipa ta.", L"It is very common: between a third and half of people go through it. Choose one small thing to do and tell someone on your team."),
     T(L"Ești tristă aproape mereu sau ai gânduri să-ți faci rău? Cere ajutor chiar azi: medicul, cineva drag sau 112.", L"Sad almost all the time, or thinking of hurting yourself? Get help today: your doctor, someone close or 112."), L"CDC, 2024", true, {"obosit", "satul", "trist", "depres", "singur", "plang", "tired", "sad", "burnout", "alone"}}};
  return v;
}
int iris_find(const std::string& q) { auto t = plain_words(q); if (t.size() < 3) return -1; int at = -1; size_t best = 0; auto& v = iris_cards(); for (size_t i = 0; i < v.size(); ++i) if (auto h = best_word(t, v[i].words); h > best) { best = h; at = int(i); } return at; }
