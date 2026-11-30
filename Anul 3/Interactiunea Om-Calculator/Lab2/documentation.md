# Raport de Testare a Uzabilității și Evaluare Euristică
**Aplicație:** Joc de Blackjack (Interfață Web)

## 1. Obiectivul Evaluării
Scopul acestui test a fost evaluarea interfeței grafice a aplicației web de Blackjack prin observarea modului în care utilizatorul naiv realizează un set de acțiuni prestabilite. Interacțiunea a fost înregistrată pentru a extrage concluzii despre claritatea interfeței.

## 2. Setul de Acțiuni Testate
1. Pornirea unei runde noi de joc.
2. Plasarea unui pariu inițial.
3. Luarea unei decizii în timpul mâinii (utilizarea opțiunilor de a cere o carte sau de a se opri).
4. Identificarea pe ecran a rezultatului final al mâinii și a soldului (balanței) curent.
5. Efectuarea tranziției către o nouă rundă sau părăsirea jocului.

## 3. Desfășurarea Interacțiunii și Observații
În urma analizei înregistrărilor de ecran, au reieșit următoarele aspecte:

* **Acțiunea 2 (Parierea):** Zona de interacțiune pentru pariere a fost evidentă, utilizatorul dând click direct și fără ezitări. Totuși, din punct de vedere funcțional, s-a observat o limitare: utilizatorul sunt constrânși la un pariu fix (ex. 10$), fără posibilitatea de a interacționa cu sume diferite.
* **Acțiunea 3 (Decizia Hit/Stand):** Contrar așteptărilor legate de posibila confuzie a terminologiei, diferența vizuală și spațială dintre butoanele principale de joc ("Hit" și "Stand") a fost foarte clară.
* **Acțiunea 4 (Rezultat și Sold):** Utilizatorilor le-a fost ușor să identifice dacă au câștigat sau au pierdut runda. Cu toate acestea, la nivelul balanței, interfața afișează doar suma totală curentă. Acest lucru a necesitat un efort cognitiv suplimentar din partea utilizatorilor, care trebuiau să rețină suma anterioară pentru a-și da seama exact cu cât le-a crescut sau scăzut soldul.
* **Acțiunea 5 (Tranziția):** Interfața de la finalul rundei s-a dovedit a fi intuitivă. Nu au existat momente de blocaj, distincția dintre butoanele de "Play Again" și "Exit" fiind evidentă și ușor de accesat.

## 4. Concluzii și Idei de Îmbunătățire
Interfața actuală este curată, stabilă și nu prezintă blocaje majore de utilizare. Cu toate acestea, pe baza observațiilor de mai sus, se impun următoarele îmbunătățiri ale produsului:

1. **Implementarea Sistemului de Pariere Dinamică (Variable Betting):**
   * *Problema:* Restricționarea la un pariu fix de 10$ limitează libertatea jucătorului.
   * *Soluția:* Modificarea interfeței pentru a permite selectarea diferitelor jetoane (ex. 10, 50, 100) sau introducerea unei sume dorite înainte de apăsarea butonului de "Deal".

2. **Detalierea Feedback-ului Financiar:**
   * *Problema:* Jucătorul trebuie să calculeze mental diferența de sold pentru a vizualiza impactul pariului tocmai încheiat.
   * *Soluția:* Adăugarea unei animații sau a unui text temporar lângă soldul principal la finalul mâinii, care să indice fluctuația sumei. De exemplu, în loc să afișeze doar `4300`, interfața va afișa `4300 (+100)` în caz de câștig, respectiv `4100 (-100)` în caz de pierdere (presupunând un sold inițial de 4200 și un pariu de 100). Această modificare va crește claritatea și va oferi o satisfacție vizuală crescută (micro-interacțiune pozitivă).