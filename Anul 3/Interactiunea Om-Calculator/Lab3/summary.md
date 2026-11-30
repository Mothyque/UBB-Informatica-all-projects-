### Raport de Evaluare a Accesibilității Web (Partea A)

* **Site evaluat:** Federația Română de Baschet (`https://www.frbaschet.ro/`)
* **Instrument utilizat:** Google Lighthouse (integrat în Chrome DevTools, versiunea 13.5.0, profil Desktop)
* **Scor general de accesibilitate:** **55 / 100**

#### Sumarul problemelor de accesibilitate identificate:

1. **Contrast insuficient între text și fundal (*Contrast*):**
   * **Problema:** Numeroase elemente text de pe pagină nu au un raport de contrast suficient față de culoarea de fundal.
   * **Impact:** Îngreunează sau face imposibilă citirea conținutului pentru utilizatorii cu deficiențe de vedere (ambliopie, daltonism) sau pentru cei care folosesc ecranul în condiții de luminozitate puternică.

2. **Lipsa etichetelor și a numelor accesibile (*Names and labels*):**
   * **Imagini fără atributul `[alt]`:** Multe elemente de tip imagine nu conțin text alternativ, făcându-le invizibile sau lipsite de sens pentru cititoarele de ecran (*screen readers*).
   * **Butoane și link-uri fără nume accesibil:** Există butoane și link-uri (iconițe sau imagini-link) care nu au text descriptiv sau atribute `aria-label`. Un screen reader le va anunța generic drept „button” sau „link”, fără a explica acțiunea lor.
   * **Elemente `<select>` și `<iframe>` fără etichete/titluri:** Lipsesc etichetele asociate (`<label>`) pentru listele derulante și atributul `title` pentru cadrele încorporate, ceea ce dezorientează utilizatorii care navighează auditiv.

3. **Lipsa atributului de limbă pe document (*Internationalization and localization*):**
   * **Problema:** Elementul rădăcină `<html>` nu are specificat atributul `lang` (ex: `lang="ro"`).
   * **Impact:** Tehnologiile asistive nu știu în ce limbă este scris conținutul și vor încerca să citească textul în limba implicită a sistemului de operare (de obicei engleză), rezultând o pronunție ininteligibilă.

4. **Structură semantică și navigare deficitară (*Navigation & Tables/Lists*):**
   * **Ordinea titlurilor (`Headings`):** Nivelurile de titluri (`<h1>` – `<h6>`) nu respectă o ordine logică descrescătoare, sărind peste niveluri, ceea ce afectează navigarea rapidă prin structura paginii.
   * **Liste malformate:** Există elemente de tip listă (`<ul>`/`<ol>`) care conțin direct alte tag-uri decât `<li>`, stricând modul în care screen reader-ele anunță numărul și structura elementelor.

5. **Ergonomie și interacțiune (*Best practices*):**
   * **Zone de atingere prea mici (*Touch targets*):** Anumite elemente interactive sunt prea mici sau prea apropiate unele de altele, fiind dificil de apăsat de către utilizatorii cu dizabilități motorii sau pe ecrane tactile.