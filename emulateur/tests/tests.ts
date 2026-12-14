// Tests de la logique portée du script Arduino (lancer : npm test).

import { isHeureEte, versLocal, phaseDepuisUtc, HEURE_MS } from '../src/temps';
import { parseFichiers, precedenteSuivante, evenementDecale, hauteurInterpolee, parseTideLine } from '../src/marees';
import { lireCapteur, historique10Jours, delta24h7j, paquets, moyenneFictive, FnMoyenne } from '../src/capteur';
import { MAREES } from '../src/generated/donnees';

let echecs = 0, total = 0;
function ok(cond: boolean, nom: string): void {
  total++;
  if (!cond) { echecs++; console.error(`ÉCHEC : ${nom}`); }
}
const L = (s: string) => Date.parse(`${s}Z`);   // heure locale naïve

// Heure d'été : règle du script V30, telle quelle. Elle bascule le 28/03/2026 et le 31/10/2026,
// alors que les dates officielles sont le 29/03 et le 25/10 (constantes 5 et 2 au lieu de 4 et 1).
ok(!isHeureEte(27, 3, 2026) && isHeureEte(28, 3, 2026), 'passage à l\'heure d\'été 2026 (script)');
ok(isHeureEte(30, 10, 2026) && !isHeureEte(31, 10, 2026), 'passage à l\'heure d\'hiver 2026 (script)');
ok(versLocal(Date.parse('2026-12-13T12:00:00Z')) === L('2026-12-13T13:00:00'), 'UTC+1 en hiver');
ok(versLocal(Date.parse('2026-07-01T12:00:00Z')) === L('2026-07-01T14:00:00'), 'UTC+2 en été');

// Phase : pleine lune du 03/01/2026 (10 h UTC), nouvelle lune du 18/01/2026 (19 h 52 UTC)
ok(phaseDepuisUtc(Date.parse('2026-01-03T10:00:00Z')) === 4, 'pleine lune 03/01/2026');
ok(phaseDepuisUtc(Date.parse('2026-01-18T20:00:00Z')) === 0, 'nouvelle lune 18/01/2026');
ok(phaseDepuisUtc(Date.parse('2026-01-26T05:00:00Z')) === 2, 'premier quartier 26/01/2026');

// Marées de Cancale
const ev = parseFichiers(MAREES.CA ?? []);
ok(ev.length > 1000, 'CA26.TXT lu');
ok(parseTideLine('# commentaire') === null && parseTideLine('2026-02-14;12:03;L;4.31;')?.coef === 0, 'parseTideLine');
{
  const { prev, next } = precedenteSuivante(ev, L('2026-12-13T12:00:00'));
  ok(prev?.t === L('2026-12-13T09:12:00') && prev.type === 'H', 'précédente = 09H12 haute');
  ok(next?.t === L('2026-12-13T16:15:00') && next.type === 'L', 'suivante = 16H15 basse');
  const surLaMinute = precedenteSuivante(ev, L('2026-12-13T16:15:30'));
  ok(surLaMinute.next?.t === L('2026-12-13T16:15:00'), 'événement de la minute courante = suivante');
  const raccord = precedenteSuivante(ev, L('2027-01-01T08:00:00'));
  ok(raccord.prev?.t === L('2027-01-01T07:54:00') && raccord.next?.t === L('2027-01-01T13:19:00'), 'CA26 + CA27 fusionnés');
  const fin = precedenteSuivante(ev, L('2027-12-01T08:00:00'));
  ok(fin.next === null && fin.prev?.t === L('2027-11-30T20:25:00'), 'après la fin des fichiers');
}
{
  // Plus proche de 10 h : 09H12 ; +1 → 16H15 ; −1 → 03H52
  const t = L('2026-12-13T10:00:00');
  ok(evenementDecale(ev, t, 0)?.t === L('2026-12-13T09:12:00'), 'événement le plus proche');
  ok(evenementDecale(ev, t, 1)?.t === L('2026-12-13T16:15:00'), 'événement suivant');
  ok(evenementDecale(ev, t, -1)?.t === L('2026-12-13T03:52:00'), 'événement précédent');
}
ok(hauteurInterpolee(0, 0, 10, 100, 2) === 10 && Math.abs(hauteurInterpolee(50, 0, 10, 100, 2) - 6) < 1e-9
  && hauteurInterpolee(100, 0, 10, 100, 2) === 2, 'interpolation demi-cosinus');

// Capteur simulé : valeurs plausibles et stables
const t0 = L('2026-12-13T12:00:00');
for (let k = 0; k < 400; k++) {
  const m = lireCapteur(t0 + k * 22 * HEURE_MS);
  if (!(m.temp > 10 && m.temp < 32 && m.hum >= 20 && m.hum <= 95)) { ok(false, `capteur plausible (${m.temp} °C, ${m.hum} %)`); break; }
}
ok(lireCapteur(t0).temp === lireCapteur(t0).temp, 'capteur déterministe');
ok(historique10Jours(t0, moyenneFictive)!.t.length === 10 && delta24h7j(t0, moyenneFictive) !== null, 'historique et delta');
{
  // Historique troué : les jours sans mesure prennent la valeur du plus proche
  const troue: FnMoyenne = (a) => (a >= t0 - 3 * 86_400_000 ? { t: 20, h: 50 } : null);
  const h = historique10Jours(t0, troue)!;
  ok(h.t.every((v) => v === 20), 'jours manquants comblés');
  ok(historique10Jours(t0, () => null) === null && historique10Jours(t0, () => null, { t: 18, h: 40 })!.t[0] === 18, 'sans historique : repli');
  ok(paquets(t0, 37, moyenneFictive)!.t.length === 10, 'paquets sur 1 an');
}

console.log(`${total - echecs}/${total} tests réussis`);
if (echecs) throw new Error(`${echecs} test(s) en échec`);
