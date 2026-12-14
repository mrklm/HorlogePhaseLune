"""Tests du convertisseur de marées : python3 -m unittest test_marees (depuis outils/)."""
import unittest
from datetime import datetime
from pathlib import Path

from marees import analyser, ecrire, fusionner, verifier, hauteur_a, Maree

CA26 = Path(__file__).resolve().parent.parent / 'donnees' / 'CA26.TXT'


def resume(marees):
    return [(m.dt.strftime('%d/%m %H:%M'), m.type, m.hauteur, m.coef) for m in marees]


ATTENDU = [
    ('14/02 05:12', 'H', 9.91, 45), ('14/02 12:03', 'L', 4.31, None), ('14/02 17:38', 'H', 10.14, 52),
    ('15/02 00:29', 'L', 4.10, None), ('15/02 05:57', 'H', 10.81, 59), ('15/02 12:52', 'L', 3.46, None),
    ('15/02 18:20', 'H', 10.99, 65),
]


class Formats(unittest.TestCase):
    def test_fichier_horloge_aller_retour(self):
        texte = CA26.read_text()
        marees, av = analyser(texte, 2026)
        self.assertEqual(av, [])
        lignes = [l for l in texte.splitlines() if l and not l.startswith('#')]
        self.assertEqual(len(marees), len(lignes))
        sortie = [l for l in ecrire(marees, 'CA', 2026).splitlines() if not l.startswith('#')]
        self.assertEqual(sortie, lignes)

    def test_annuaire_jour_par_jour(self):
        texte = """Annuaire des marées — PM : pleine mer, BM : basse mer
        Samedi 14 février 2026
        PM 05:12 9,91 m coef. 45
        BM 12:03 4,31 m
        PM 17:38 10,14 m coef. 52
        Dimanche 15 février 2026
        BM 00:29 4,10 m
        PM 05:57 10,81 m coef. 59
        BM 12:52 3,46 m
        PM 18:20 10,99 m coef. 65
        """
        marees, av = analyser(texte, 2026)
        self.assertEqual(av, [])
        self.assertEqual(resume(marees), ATTENDU)

    def test_tableau_mensuel_en_colonnes(self):
        texte = """Février 2026
        Jour\tHeures\t\t\t\tHauteurs\t\t\t\tCoef
        Sam. 14\t05h12\t12h03\t17h38\t\t9,91m\t4,31m\t10,14m\t\t45\t52
        Dim. 15\t00h29\t05h57\t12h52\t18h20\t4,10m\t10,81m\t3,46m\t10,99m\t59\t65
        """
        marees, av = analyser(texte, 2026)
        self.assertEqual(av, [])
        self.assertEqual(resume(marees), ATTENDU)

    def test_csv(self):
        texte = "date;heure;type;hauteur;coef\n14/02/2026;05:12;PM;9,91;45\n14/02/2026;12:03;BM;4,31;\n"
        marees, _ = analyser(texte, 2026)
        self.assertEqual(resume(marees), ATTENDU[:2])

    def test_utc(self):
        hiver, _ = analyser('14/02/2026 04:12 PM 9,91 m 45', 2026, utc=True)
        ete, _ = analyser('14/07/2026 03:12 PM 9,91 m 45', 2026, utc=True)
        self.assertEqual(hiver[0].dt, datetime(2026, 2, 14, 5, 12))
        self.assertEqual(ete[0].dt, datetime(2026, 7, 14, 5, 12))


class Controles(unittest.TestCase):
    def test_trou_et_alternance(self):
        m = [Maree(datetime(2026, 1, 1, 0, 0), 'H', 10, 80), Maree(datetime(2026, 1, 1, 6, 0), 'L', 3),
             Maree(datetime(2026, 1, 2, 6, 0), 'L', 3)]
        av = verifier(m)
        self.assertTrue(any(a.startswith('Trou') for a in av))
        m[2] = Maree(datetime(2026, 1, 1, 12, 0), 'L', 3)
        self.assertTrue(any('Deux basses' in a for a in verifier(m)))

    def test_fusion_et_interpolation(self):
        a = [Maree(datetime(2026, 1, 1, 0, 0), 'H', 10, 80)]
        b = [Maree(datetime(2026, 1, 1, 0, 0), 'H', 11, 81), Maree(datetime(2026, 1, 1, 6, 0), 'L', 3)]
        f = fusionner(a, b)
        self.assertEqual([m.hauteur for m in f], [11, 3])
        self.assertAlmostEqual(hauteur_a(f, datetime(2026, 1, 1, 3, 0)), 7)


if __name__ == '__main__':
    unittest.main()
