#!/usr/bin/env python3
"""Convertisseur de marées pour l'horloge phase de lune.

Transforme des horaires de marées copiés depuis un site ou un annuaire (texte collé, .txt, .csv ou .pdf)
en fichier XXAA.TXT pour la carte SD de l'horloge et l'émulateur :

    AAAA-MM-JJ;HH:MM;H|L;hauteur_m;coef      (heure locale, coefficient sur les pleines mers)

Fenêtre :           python3 marees.py
Ligne de commande : python3 marees.py --code CA --annee 2027 source.txt [autre.txt …] [-o CA27.TXT]
Annuaire (.odt) :   python3 marees.py --annuaire "marees 2027.odt" --annee 2027 [-d dossier]

Annuaire : un document de plusieurs localités, chacune annoncée par une ligne « ------- Nom », puis pour chaque
mois son nom, et pour chaque jour « samedi 2 », « Marée haute 02h02 9.28m », le coefficient seul sur une ligne
après la pleine mer… Les autres lignes (lune, saint, lever et coucher du soleil) sont ignorées. L'année de chaque
mois est déduite des noms des jours (décembre de l'année précédente, par exemple).

Le texte est lu jour par jour : pour chaque date trouvée, on relève dans l'ordre les heures, les types
(PM / BM, pleine mer / basse mer, H / L…), les hauteurs et les coefficients, qu'ils soient sur une même ligne
ou regroupés en colonnes. Sans type indiqué, pleines et basses mers sont déduites des hauteurs.
"""
from __future__ import annotations

import argparse
import html
import math
import re
import shutil
import subprocess
import sys
import unicodedata
import zipfile
from dataclasses import dataclass, field
from datetime import date, datetime, timedelta, timezone
from pathlib import Path
from zoneinfo import ZoneInfo

LOCALITES = {'SC': 'Saint Cast', 'SM': 'Saint Malo', 'CA': 'Cancale', 'GR': 'Granville'}
FORMAT = '# Format: YYYY-MM-DD;HH:MM;H|L;hauteur_m;coef'
PARIS = ZoneInfo('Europe/Paris')


@dataclass
class Maree:
    dt: datetime            # heure locale, naïve
    type: str               # 'H' (pleine mer) ou 'L' (basse mer)
    hauteur: float
    coef: int | None = None

    def ligne(self) -> str:
        coef = str(self.coef) if self.type == 'H' and self.coef else ''
        return f'{self.dt:%Y-%m-%d;%H:%M};{self.type};{self.hauteur:.2f};{coef}'


# ---------------------------------------------------------------------------
# Analyse du texte
# ---------------------------------------------------------------------------
MOIS = {
    'janv': 1, 'jan': 1, 'févr': 2, 'fevr': 2, 'fév': 2, 'fev': 2, 'mars': 3, 'mar': 3, 'avr': 4, 'mai': 5,
    'juin': 6, 'juil': 7, 'août': 8, 'aout': 8, 'aoû': 8, 'sept': 9, 'sep': 9, 'oct': 10, 'nov': 11,
    'déc': 12, 'dec': 12,
}
_MOIS_RE = r'(?:janv|févr|fevr|fév|fev|mars|avr|mai|juin|juil|août|aout|aoû|sept|sep|oct|nov|déc|dec|jan)[a-zéû]*\.?'
_JOURS_RE = r'(?:lundi|mardi|mercredi|jeudi|vendredi|samedi|dimanche|lun|mar|mer|jeu|ven|sam|dim)\.?'
_SEP = r'(?<![\w\'’])'
_FIN = r'(?![\w\'’])'

JETON = re.compile('|'.join([
    r'(?P<iso>\b(?P<iy>\d{4})-(?P<im>\d{1,2})-(?P<id>\d{1,2})\b)',
    r'(?P<num>\b(?P<nj>\d{1,2})/(?P<nm>\d{1,2})(?:/(?P<na>\d{2,4}))?\b'
    r'|\b(?P<pj>\d{1,2})\.(?P<pm>\d{1,2})\.(?P<pa>\d{2,4})\b)',
    rf'(?P<texte>(?:{_JOURS_RE}\s+)?\b(?P<tj>\d{{1,2}})(?:er)?\s+(?P<tm>{_MOIS_RE})(?:\s+(?P<ta>\d{{4}}))?)',
    rf'(?P<entete>\b(?P<em>{_MOIS_RE})\s+(?P<ea>\d{{4}})\b)',
    rf'(?P<jour>{_SEP}{_JOURS_RE}\s+(?P<jj>\d{{1,2}})\b)',
    r'(?P<heure>\b(?P<hh>\d{1,2})\s*[hH:]\s*(?P<hm>\d{2})\b)',
    rf'(?P<type>{_SEP}(?P<ty>pleine\s+mer|basse\s+mer|mar[ée]e\s+haute|mar[ée]e\s+basse|haute|basse'
    rf'|P\.?M\.?|B\.?M\.?|high|low|H|L){_FIN})',
    r'(?P<hauteur>\b(?P<hd>\d{1,2}[.,]\d{1,3})\s*(?:m\b)?|\b(?P<hi>\d{1,2})\s*m\b)',
    r'(?P<coef>\b(?P<cv>\d{2,3})\b)',
]), re.IGNORECASE)


def _type(mot: str) -> str:
    m = re.sub(r'[\s.]', '', mot.lower())
    return 'H' if m in ('pleinemer', 'maréehaute', 'mareehaute', 'haute', 'pm', 'high', 'h') else 'L'


def _mois(mot: str) -> int:
    m = mot.lower().rstrip('.')
    for cle in sorted(MOIS, key=len, reverse=True):
        if m.startswith(cle):
            return MOIS[cle]
    raise ValueError(mot)


@dataclass
class _Jour:
    jour: date
    heures: list[tuple[int, int]] = field(default_factory=list)
    types: list[str] = field(default_factory=list)
    hauteurs: list[float] = field(default_factory=list)
    coefs: list[int] = field(default_factory=list)


def _jetons(texte: str, annee: int):
    """Découpe le texte en jours : (_Jour, …). Les jetons avant la première date sont ignorés."""
    jours: list[_Jour] = []
    mois_courant, annee_courante = None, annee

    def nouveau(d: date):
        if not jours or jours[-1].jour != d:
            jours.append(_Jour(d))

    for m in JETON.finditer(texte):
        g = m.groupdict()
        k = m.lastgroup
        try:
            if k == 'iso':
                nouveau(date(int(g['iy']), int(g['im']), int(g['id'])))
            elif k == 'num':
                j, mo, a = (g['nj'], g['nm'], g['na']) if g['nj'] else (g['pj'], g['pm'], g['pa'])
                a = int(a) if a else annee_courante
                if a < 100:
                    a += 2000
                nouveau(date(a, int(mo), int(j)))
            elif k == 'texte':
                annee_courante = int(g['ta']) if g['ta'] else annee_courante
                mois_courant = _mois(g['tm'])
                nouveau(date(annee_courante, mois_courant, int(g['tj'])))
            elif k == 'entete':
                mois_courant, annee_courante = _mois(g['em']), int(g['ea'])
            elif k == 'jour':
                if mois_courant:
                    nouveau(date(annee_courante, mois_courant, int(g['jj'])))
            elif not jours:
                continue
            elif k == 'heure':
                h, mi = int(g['hh']), int(g['hm'])
                if h < 24 and mi < 60:
                    jours[-1].heures.append((h, mi))
            elif k == 'type':
                jours[-1].types.append(_type(g['ty']))
            elif k == 'hauteur':
                jours[-1].hauteurs.append(float((g['hd'] or g['hi']).replace(',', '.')))
            elif k == 'coef':
                v = int(g['cv'])
                if 20 <= v <= 120:
                    jours[-1].coefs.append(v)
        except ValueError:
            continue     # date impossible (31/02…) : ignorée
    return jours


def analyser(texte: str, annee: int, utc: bool = False) -> tuple[list[Maree], list[str]]:
    """Texte libre -> marées triées, avec les avertissements de lecture."""
    avert: list[str] = []
    brutes = []           # (datetime, type|None, hauteur|None, coef|None, coefs_du_jour, index_dans_jour)
    for j in _jetons(texte, annee):
        n = len(j.heures)
        if n == 0:
            continue
        if j.hauteurs and len(j.hauteurs) != n:
            avert.append(f'{j.jour:%d/%m/%Y} : {n} heures mais {len(j.hauteurs)} hauteurs, jour ignoré.')
            continue
        if j.types and len(j.types) != n:
            avert.append(f'{j.jour:%d/%m/%Y} : {n} heures mais {len(j.types)} types (PM/BM), types déduits '
                         'des hauteurs.')
        types = j.types if len(j.types) == n else [None] * n
        haut = j.hauteurs or [None] * n
        jour_brut = []
        for (h, mi), ty, ha in zip(j.heures, types, haut):
            dt = datetime(j.jour.year, j.jour.month, j.jour.day, h, mi)
            if utc:
                dt = dt.replace(tzinfo=timezone.utc).astimezone(PARIS).replace(tzinfo=None)
            jour_brut.append([dt, ty, ha, None])
        brutes.append((jour_brut, j.coefs, j.jour))

    # Types manquants : déduits des hauteurs voisines
    tout = [e for jb, _, _ in brutes for e in jb]
    tout.sort(key=lambda e: e[0])
    if any(e[1] is None for e in tout):
        if any(e[2] is None for e in tout):
            avert.append('Ni type (PM/BM) ni hauteur pour certaines marées : impossible de les classer.')
        for i, e in enumerate(tout):
            if e[1] is not None or e[2] is None:
                continue
            voisins = [tout[k][2] for k in (i - 1, i + 1) if 0 <= k < len(tout) and tout[k][2] is not None]
            if voisins:
                e[1] = 'H' if e[2] > sum(voisins) / len(voisins) else 'L'

    # Coefficients : un par marée (gardés sur les pleines mers) ou un par pleine mer, dans l'ordre
    for jour_brut, coefs, jour in brutes:
        pm = [e for e in jour_brut if e[1] == 'H']
        if len(coefs) == len(jour_brut) and len(coefs) != len(pm):
            for e, c in zip(jour_brut, coefs):
                if e[1] == 'H':
                    e[3] = c
        elif len(coefs) <= len(pm):
            for e, c in zip(pm, coefs):
                e[3] = c
        else:
            avert.append(f'{jour:%d/%m/%Y} : plus de coefficients que de pleines mers, coefficients ignorés.')

    marees = []
    for dt, ty, ha, co in tout:
        if ty is None or ha is None:
            avert.append(f'{dt:%d/%m/%Y %H:%M} : marée incomplète (type ou hauteur manquant), ignorée.')
            continue
        marees.append(Maree(dt, ty, ha, co))
    if not marees and not avert:
        avert.append('Aucune marée trouvée : il faut au moins une date et, pour chaque marée, une heure et une '
                     'hauteur.')
    return fusionner([], marees), avert


def _texte_odt(chemin: Path) -> str:
    """Texte d'un document LibreOffice (.odt) : un paragraphe par ligne."""
    with zipfile.ZipFile(chemin) as z:
        x = z.read('content.xml').decode('utf-8')
    x = re.sub(r'<text:tab/>', '\t', x)
    x = re.sub(r'<text:line-break/>', '\n', x)
    x = re.sub(r'<text:s(?: text:c="(\d+)")?/>', lambda m: ' ' * int(m.group(1) or 1), x)
    x = re.sub(r'</text:p>|</text:h>|</table:table-row>', '\n', x)
    x = re.sub(r'</table:table-cell>', '\t', x)
    return html.unescape(re.sub(r'<[^>]+>', '', x))


def lire_fichier(chemin: Path) -> str:
    """Texte d'un fichier .txt / .csv / .odt / .pdf (pdftotext requis pour les PDF)."""
    if chemin.suffix.lower() == '.odt':
        return _texte_odt(chemin)
    if chemin.suffix.lower() == '.pdf':
        if not shutil.which('pdftotext'):
            raise RuntimeError('La lecture des PDF demande « pdftotext » (paquet poppler-utils).')
        return subprocess.run(['pdftotext', '-layout', str(chemin), '-'], capture_output=True, text=True,
                              check=True).stdout
    brut = chemin.read_bytes()
    for enc in ('utf-8-sig', 'cp1252'):
        try:
            return brut.decode(enc)
        except UnicodeDecodeError:
            pass
    return brut.decode('latin-1')


# ---------------------------------------------------------------------------
# Annuaire de plusieurs localités (document .odt de l'utilisateur)
# ---------------------------------------------------------------------------
def _sans_accents(s: str) -> str:
    return unicodedata.normalize('NFD', s.lower()).encode('ascii', 'ignore').decode()


def code_localite(nom: str) -> str | None:
    n = re.sub(r'[^a-z]', '', _sans_accents(nom).replace('saint', 'st'))
    for cle, code in (('stmalo', 'SM'), ('stcast', 'SC'), ('cancale', 'CA'), ('granville', 'GR')):
        if cle in n:
            return code
    return None


_SECTION = re.compile(r'^-{3,}\s*(.+?)\s*$')
_MOIS_SEUL = re.compile(r'^(janvier|fevrier|mars|avril|mai|juin|juillet|aout|septembre|octobre|novembre|decembre)'
                        r'(?:\s+(\d{4}))?$')
# En-tête « Cancale décembre 2026 : » : localité et mois sur une seule ligne
_SECTION_MOIS = re.compile(r'^(.+?)\s+(janvier|fevrier|mars|avril|mai|juin|juillet|aout|septembre|octobre|novembre|decembre)'
                           r'\s+(\d{4})\s*:?$')
_NOMS_MOIS = ['janvier', 'fevrier', 'mars', 'avril', 'mai', 'juin', 'juillet', 'aout', 'septembre', 'octobre',
              'novembre', 'decembre']
_JOURS = ('lundi', 'mardi', 'mercredi', 'jeudi', 'vendredi', 'samedi', 'dimanche')
_JOUR_SEUL = re.compile(r'^(lundi|mardi|mercredi|jeudi|vendredi|samedi|dimanche)\s+(\d{1,2})(?:er)?$')
_MAREE = re.compile(r'^(?:maree\s+(haute|basse)\s+|(pm|bm)\s+)?(\d{1,2})\s*[h:]\s*(\d{2})\s+(\d{1,2}[.,]\d{1,3})\s*m$')
_COEF = re.compile(r'^(\d{2,3})$')


def est_annuaire(texte: str) -> bool:
    return any(((m := _SECTION.match(l.strip())) and code_localite(m.group(1)))
               or ((m := _SECTION_MOIS.match(_sans_accents(l.strip()))) and code_localite(m.group(1)))
               for l in texte.splitlines())


def analyser_annuaire(texte: str, annee: int) -> tuple[dict[str, list[Maree]], list[str]]:
    """Annuaire multi-localités -> {code: marées triées}, avertissements."""
    av: list[str] = []
    blocs = []        # [code, mois, année indiquée, [éléments]]
    code = None
    for brute in texte.splitlines():
        l = _sans_accents(brute.strip())
        if not l:
            continue
        if m := _SECTION.match(brute.strip()):
            code = code_localite(m.group(1))
            if not code:
                av.append(f'Localité inconnue ignorée : « {m.group(1)} ».')
            continue
        if (m := _SECTION_MOIS.match(l)) and code_localite(m.group(1)):
            code = code_localite(m.group(1))
            blocs.append([code, _NOMS_MOIS.index(m.group(2)) + 1, int(m.group(3)), []])
            continue
        if code is None:
            continue
        if m := _MOIS_SEUL.match(l):
            blocs.append([code, _NOMS_MOIS.index(m.group(1)) + 1, int(m.group(2)) if m.group(2) else None, []])
            continue
        if not blocs or blocs[-1][0] != code:
            continue
        if m := _JOUR_SEUL.match(l):
            blocs[-1][3].append(('jour', _JOURS.index(m.group(1)), int(m.group(2))))
        elif m := _MAREE.match(l):
            ty = m.group(1) or m.group(2)
            ty = None if ty is None else ('H' if ty in ('haute', 'pm') else 'L')
            if ty is None:
                av.append(f'{LOCALITES[code]} : ligne sans type (« {brute.strip()} »), type déduit des hauteurs.')
            blocs[-1][3].append(('maree', ty, int(m.group(3)), int(m.group(4)), float(m.group(5).replace(',', '.'))))
        elif m := _COEF.match(l):
            blocs[-1][3].append(('coef', int(m.group(1))))

    brutes: dict[str, list[list]] = {}
    for code, mois, an_indique, elems in blocs:
        nom_bloc = f'{LOCALITES[code]}, {_NOMS_MOIS[mois - 1]}'
        # Année du mois : celle que donnent les noms des jours (année choisie, précédente ou suivante)
        jours = [(e[1], e[2]) for e in elems if e[0] == 'jour']

        def accord(a: int) -> int:
            n = 0
            for js, j in jours:
                try:
                    n += date(a, mois, j).weekday() == js
                except ValueError:
                    pass
            return n
        if an_indique:
            an = an_indique
        else:
            an = max((annee, annee - 1, annee + 1), key=accord) if jours else annee
        if jours and accord(an) < len(jours):
            av.append(f'{nom_bloc} {an} : {len(jours) - accord(an)} nom(s) de jour ne correspondent pas à la date.')
        jour = 1         # marées avant le premier « lundi 1 » : jour 1
        liste = brutes.setdefault(code, [])
        derniere_pm = None
        for e in elems:
            if e[0] == 'jour':
                jour = e[2]
            elif e[0] == 'maree':
                try:
                    dt = datetime(an, mois, jour, e[2], e[3])
                except ValueError:
                    av.append(f'{nom_bloc} : date impossible (jour {jour}), marée ignorée.')
                    continue
                ev = [dt, e[1], e[4], None]
                liste.append(ev)
                if e[1] == 'H':
                    derniere_pm = ev
            elif e[0] == 'coef':
                if derniere_pm is not None and derniere_pm[3] is None:
                    derniere_pm[3] = e[1]
                else:
                    av.append(f'{nom_bloc} {jour} : coefficient {e[1]} sans pleine mer, ignoré.')

    res = {}
    for code, liste in brutes.items():
        liste.sort(key=lambda e: e[0])
        for i, e in enumerate(liste):
            if e[1] is None:
                voisins = [liste[k][2] for k in (i - 1, i + 1) if 0 <= k < len(liste)]
                e[1] = 'H' if e[2] > sum(voisins) / len(voisins) else 'L'
        res[code] = fusionner([], [Maree(dt, ty, h, c if ty == 'H' else None) for dt, ty, h, c in liste])
    if not res:
        av.append('Aucune localité reconnue (lignes « ------- Saint Malo », « ------- Cancale »…).')
    return res, av


# ---------------------------------------------------------------------------
# Fichier XXAA.TXT
# ---------------------------------------------------------------------------
def fusionner(existantes: list[Maree], nouvelles: list[Maree]) -> list[Maree]:
    """Fusion triée ; une nouvelle marée remplace celle de même date et heure."""
    d = {m.dt: m for m in existantes}
    d.update({m.dt: m for m in nouvelles})
    return [d[k] for k in sorted(d)]


def ecrire(marees: list[Maree], code: str, annee: int) -> str:
    gardees = [m for m in marees if m.dt.year == annee]
    nom = LOCALITES.get(code, code)
    if gardees:
        tete = f'# Marees {nom} {annee} (extrait: {gardees[0].dt:%Y-%m-%d} -> {gardees[-1].dt:%Y-%m-%d})'
    else:
        tete = f'# Marees {nom} {annee}'
    return '\n'.join([tete, FORMAT, *(m.ligne() for m in gardees)]) + '\n'


def verifier(marees: list[Maree]) -> list[str]:
    """Contrôles de cohérence : alternance, écarts entre marées, hauteurs, coefficients."""
    av = []
    for a, b in zip(marees, marees[1:]):
        ecart = b.dt - a.dt
        if ecart > timedelta(hours=9):
            av.append(f'Trou : rien entre le {a.dt:%d/%m/%Y %H:%M} et le {b.dt:%d/%m/%Y %H:%M}.')
        elif a.type == b.type:
            av.append(f'Deux {"pleines" if a.type == "H" else "basses"} mers de suite : '
                      f'{a.dt:%d/%m/%Y %H:%M} et {b.dt:%d/%m/%Y %H:%M}.')
        elif ecart < timedelta(hours=3):
            av.append(f'Marées très rapprochées : {a.dt:%d/%m/%Y %H:%M} et {b.dt:%d/%m/%Y %H:%M}.')
        elif (a.type == 'H') != (a.hauteur > b.hauteur):
            av.append(f'Hauteurs incohérentes : {a.dt:%d/%m/%Y %H:%M} ({a.type} {a.hauteur:.2f} m) et '
                      f'{b.dt:%d/%m/%Y %H:%M} ({b.type} {b.hauteur:.2f} m).')
    sans = sum(1 for m in marees if m.type == 'H' and not m.coef)
    if sans:
        av.append(f'{sans} pleine(s) mer(s) sans coefficient.')
    return av


def hauteur_a(marees: list[Maree], t: datetime) -> float | None:
    """Hauteur d'eau interpolée comme sur l'horloge (demi-cosinus entre deux marées)."""
    for a, b in zip(marees, marees[1:]):
        if a.dt <= t <= b.dt:
            f = (t - a.dt) / (b.dt - a.dt) if b.dt > a.dt else 0
            return (a.hauteur + b.hauteur) / 2 + (a.hauteur - b.hauteur) / 2 * math.cos(math.pi * f)
    return None


# ---------------------------------------------------------------------------
# Fenêtre
# ---------------------------------------------------------------------------
def fenetre() -> None:
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk

    racine = tk.Tk()
    racine.title('Marées pour l\'horloge phase de lune')
    racine.geometry('1100x760')
    racine.minsize(900, 600)

    marees: list[Maree] = []           # marées de la localité affichée
    stock: dict[str, list[Maree]] = {}  # marées des autres localités
    code_affiche = ['CA']
    jour_vue = [date.today()]
    donnees = Path(__file__).resolve().parent.parent / 'donnees'

    # --- Barre du haut : localité, année, UTC
    haut = ttk.Frame(racine, padding=8)
    haut.pack(fill='x')
    ttk.Label(haut, text='Localité :').pack(side='left')
    choix_loc = ttk.Combobox(haut, state='readonly', width=16,
                             values=[f'{n} ({c})' for c, n in LOCALITES.items()])
    choix_loc.current(list(LOCALITES).index('CA'))
    choix_loc.pack(side='left', padx=(4, 16))
    ttk.Label(haut, text='Année :').pack(side='left')
    annee = tk.IntVar(value=date.today().year + (1 if date.today().month >= 10 else 0))
    ttk.Spinbox(haut, from_=2020, to=2099, textvariable=annee, width=6).pack(side='left', padx=(4, 16))
    utc = tk.BooleanVar(value=False)
    ttk.Checkbutton(haut, text='Heures de la source en UTC (converties en heure de Paris)',
                    variable=utc).pack(side='left')

    def code() -> str:
        return list(LOCALITES)[choix_loc.current()]

    def changer_localite(*_):
        nonlocal marees
        stock[code_affiche[0]] = marees
        code_affiche[0] = code()
        marees = stock.get(code_affiche[0], [])
        actualiser(aller_a=marees[0].dt.date() if marees and not any(
            m.dt.date() == jour_vue[0] for m in marees) else None)

    choix_loc.bind('<<ComboboxSelected>>', changer_localite)

    def choisir_localite(c: str) -> None:
        choix_loc.current(list(LOCALITES).index(c))
        changer_localite()

    corps = ttk.PanedWindow(racine, orient='horizontal')
    corps.pack(fill='both', expand=True, padx=8)

    # --- Gauche : texte source
    gauche = ttk.Frame(corps)
    corps.add(gauche, weight=1)
    ttk.Label(gauche, text='Collez ici les horaires (un mois ou plus), ou ouvrez un fichier :').pack(anchor='w')
    source = tk.Text(gauche, wrap='none', font=('monospace', 10), undo=True)
    source.pack(fill='both', expand=True, pady=4)
    bs = ttk.Frame(gauche)
    bs.pack(fill='x')

    # --- Droite : résumé, aperçu, avertissements
    droite = ttk.Frame(corps)
    corps.add(droite, weight=1)
    resume = ttk.Label(droite, text='Aucune marée.', font=('TkDefaultFont', 11, 'bold'))
    resume.pack(anchor='w')
    nav = ttk.Frame(droite)
    nav.pack(fill='x', pady=4)
    titre_vue = ttk.Label(nav, text='')
    canvas = tk.Canvas(droite, height=280, background='#000', highlightthickness=0)
    canvas.pack(fill='x')
    ttk.Label(droite, text='Contrôles :').pack(anchor='w', pady=(8, 0))
    avert = tk.Text(droite, height=10, wrap='word', font=('TkDefaultFont', 9))
    avert.pack(fill='both', expand=True, pady=4)

    def afficher_avert(lignes: list[str]) -> None:
        avert.configure(state='normal')
        avert.delete('1.0', 'end')
        avert.insert('end', '\n'.join(lignes) if lignes else 'Aucune anomalie.')
        avert.configure(state='disabled')

    def dessiner(*_):
        canvas.delete('all')
        w, h = canvas.winfo_width(), canvas.winfo_height()
        debut = datetime.combine(jour_vue[0], datetime.min.time())
        fin = debut + timedelta(days=3)
        titre_vue.configure(text=f'Du {debut:%d/%m/%Y} au {fin - timedelta(days=1):%d/%m/%Y}')
        if w < 50:
            return
        vues = [m for m in marees if debut - timedelta(hours=8) <= m.dt <= fin + timedelta(hours=8)]
        if len(vues) < 2:
            canvas.create_text(w / 2, h / 2, text='Pas de marées sur ces jours.', fill='#888')
            return
        hmin = min(m.hauteur for m in vues) - 0.5
        hmax = max(m.hauteur for m in vues) + 0.5
        g, d_, t_, b_ = 40, 10, 20, 30
        X = lambda t: g + (t - debut) / (fin - debut) * (w - g - d_)     # noqa: E731
        Y = lambda v: t_ + (hmax - v) / (hmax - hmin) * (h - t_ - b_)   # noqa: E731
        for j in range(4):                                              # jours
            x = X(debut + timedelta(days=j))
            canvas.create_line(x, t_, x, h - b_, fill='#333')
            if j < 3:
                canvas.create_text(x + 4, h - b_ + 12, anchor='w', fill='#aaa',
                                   text=f'{debut + timedelta(days=j):%a %d/%m}')
        for v in range(math.ceil(hmin), math.floor(hmax) + 1, 2):       # mètres
            canvas.create_line(g, Y(v), w - d_, Y(v), fill='#222')
            canvas.create_text(g - 4, Y(v), anchor='e', fill='#888', text=f'{v} m')
        pts = []
        t = debut
        while t <= fin:
            v = hauteur_a(vues, t)
            if v is not None:
                pts += [X(t), Y(v)]
            t += timedelta(minutes=10)
        if len(pts) >= 4:
            canvas.create_line(*pts, fill='#00b4ff', width=2, smooth=True)
        for m in vues:
            if debut <= m.dt <= fin:
                x, y = X(m.dt), Y(m.hauteur)
                canvas.create_oval(x - 3, y - 3, x + 3, y + 3, fill='#fff', outline='')
                etiquette = f'{m.dt:%Hh%M}\n{m.hauteur:.2f}' + (f'\n({m.coef})' if m.coef else '')
                canvas.create_text(x, y + (-8 if m.type == 'H' else 8), anchor='s' if m.type == 'H' else 'n',
                                   fill='#ccc', text=etiquette, font=('TkDefaultFont', 8), justify='center')
        maintenant = datetime.now()
        if debut <= maintenant <= fin:
            canvas.create_line(X(maintenant), t_, X(maintenant), h - b_, fill='#d00')

    def deplacer(jours: int):
        jour_vue[0] += timedelta(days=jours)
        dessiner()

    ttk.Button(nav, text='◀ 3 jours', command=lambda: deplacer(-3)).pack(side='left')
    ttk.Button(nav, text='◀ 1 jour', command=lambda: deplacer(-1)).pack(side='left', padx=4)
    titre_vue.pack(side='left', expand=True)
    ttk.Button(nav, text='3 jours ▶', command=lambda: deplacer(3)).pack(side='right')
    ttk.Button(nav, text='1 jour ▶', command=lambda: deplacer(1)).pack(side='right', padx=4)
    canvas.bind('<Configure>', dessiner)

    def actualiser(lecture: list[str] | None = None, aller_a: date | None = None):
        if marees:
            dans = sum(1 for m in marees if m.dt.year == annee.get())
            resume.configure(text=f'{len(marees)} marées, du {marees[0].dt:%d/%m/%Y} au {marees[-1].dt:%d/%m/%Y}'
                                  f' ({dans} en {annee.get()})')
        else:
            resume.configure(text='Aucune marée.')
        if aller_a:
            jour_vue[0] = aller_a
        afficher_avert((lecture or []) + verifier(marees))
        dessiner()

    def charger_annuaire(texte: str, nom: str):
        nonlocal marees
        res, lecture = analyser_annuaire(texte, annee.get())
        stock[code_affiche[0]] = marees
        bilan = []
        for c, lues in res.items():
            stock[c] = fusionner(stock.get(c, []), lues)
            dans = [m for m in lues if m.dt.year == annee.get()]
            bilan.append(f'{LOCALITES[c]} : {len(dans)} marées en {annee.get()}'
                         + (f' (du {dans[0].dt:%d/%m} au {dans[-1].dt:%d/%m})' if dans else '')
                         + (f', {len(lues) - len(dans)} hors de {annee.get()}' if len(lues) > len(dans) else '') + '.')
            for a in verifier(dans):
                lecture.append(f'{LOCALITES[c]} : {a}')
        marees = stock.get(code_affiche[0], [])
        if res and code_affiche[0] not in res:
            choisir_localite(next(iter(res)))
        actualiser([f'Annuaire {nom} :'] + bilan + lecture, date(annee.get(), 1, 1) if res else None)
        if res:
            messagebox.showinfo('Annuaire lu', '\n'.join(bilan) + '\n\nChoisissez la localité pour voir ses marées, '
                                'puis « Enregistrer toutes les localités… ».')

    def ajouter():
        nonlocal marees
        texte = source.get('1.0', 'end')
        if est_annuaire(texte):
            charger_annuaire(texte, '(texte collé)')
            return
        try:
            nouvelles, lecture = analyser(texte, annee.get(), utc.get())
        except tk.TclError:
            messagebox.showerror('Année', 'Année invalide.')
            return
        if not nouvelles:
            afficher_avert(lecture)
            return
        avant = {m.dt for m in marees}
        marees = fusionner(marees, nouvelles)
        rempl = sum(1 for m in nouvelles if m.dt in avant)
        lecture.insert(0, f'Lecture : {len(nouvelles)} marées ({len(nouvelles) - rempl} ajoutées, '
                          f'{rempl} remplacées), du {nouvelles[0].dt:%d/%m/%Y} au {nouvelles[-1].dt:%d/%m/%Y}.')
        actualiser(lecture, nouvelles[0].dt.date())

    def ouvrir_source():
        ch = filedialog.askopenfilename(title='Fichier source', filetypes=[
            ('Texte, CSV, ODT, PDF', '*.txt *.TXT *.csv *.odt *.pdf'), ('Tous les fichiers', '*')])
        if not ch:
            return
        try:
            texte = lire_fichier(Path(ch))
        except Exception as e:     # noqa: BLE001
            messagebox.showerror('Lecture impossible', str(e))
            return
        if est_annuaire(texte):
            charger_annuaire(texte, Path(ch).name)
            return
        source.delete('1.0', 'end')
        source.insert('1.0', texte)

    def ouvrir_xxaa():
        nonlocal marees
        ch = filedialog.askopenfilename(title='Fichier de marées de l\'horloge', initialdir=donnees,
                                        filetypes=[('Marées XXAA.TXT', '*.TXT *.txt')])
        if not ch:
            return
        m = re.match(r'([A-Za-z]{2})(\d{2})\.txt$', Path(ch).name, re.IGNORECASE)
        if m and m.group(1).upper() in LOCALITES:
            annee.set(2000 + int(m.group(2)))
            choisir_localite(m.group(1).upper())
        lues, lecture = analyser(lire_fichier(Path(ch)), annee.get())
        marees = fusionner(marees, lues)
        actualiser([f'{Path(ch).name} : {len(lues)} marées chargées.'] + lecture,
                   lues[0].dt.date() if lues else None)

    def tout_effacer():
        nonlocal marees
        if (marees or any(stock.values())) and not messagebox.askyesno(
                'Tout effacer', 'Effacer les marées lues de toutes les localités ?'):
            return
        marees = []
        stock.clear()
        actualiser()

    def enregistrer():
        a = annee.get()
        gardees = [m for m in marees if m.dt.year == a]
        if not gardees:
            messagebox.showwarning('Rien à enregistrer', f'Aucune marée en {a}.')
            return
        hors = len(marees) - len(gardees)
        if hors and not messagebox.askyesno('Autres années', f'{hors} marées hors de {a} ne seront pas '
                                            'enregistrées dans ce fichier. Continuer ?'):
            return
        ch = filedialog.asksaveasfilename(title='Enregistrer', initialdir=donnees,
                                          initialfile=f'{code()}{a % 100:02d}.TXT', defaultextension='.TXT')
        if not ch:
            return
        Path(ch).write_text(ecrire(marees, code(), a), encoding='ascii', newline='\n')
        messagebox.showinfo('Enregistré', f'{len(gardees)} marées enregistrées dans {Path(ch).name}.\n\n'
                            'Copiez ce fichier sur la carte SD de l\'horloge, ou dans donnees/ pour l\'émulateur.')

    def enregistrer_tout():
        a = annee.get()
        stock[code_affiche[0]] = marees
        prets = {c: [m for m in ms if m.dt.year == a] for c, ms in stock.items()}
        prets = {c: ms for c, ms in prets.items() if ms}
        if not prets:
            messagebox.showwarning('Rien à enregistrer', f'Aucune marée en {a}.')
            return
        dossier = filedialog.askdirectory(title='Dossier où enregistrer les fichiers', initialdir=donnees)
        if not dossier:
            return
        noms = []
        for c, ms in prets.items():
            nom = f'{c}{a % 100:02d}.TXT'
            (Path(dossier) / nom).write_text(ecrire(ms, c, a), encoding='ascii', newline='\n')
            noms.append(f'{nom} : {len(ms)} marées ({LOCALITES[c]})')
        messagebox.showinfo('Enregistré', '\n'.join(noms) + '\n\nCopiez ces fichiers sur la carte SD de l\'horloge, '
                            'ou dans donnees/ pour l\'émulateur.')

    ttk.Button(bs, text='Ouvrir un fichier…', command=ouvrir_source).pack(side='left')
    ttk.Button(bs, text='Vider', command=lambda: source.delete('1.0', 'end')).pack(side='left', padx=4)
    ttk.Button(bs, text='Ajouter aux marées →', command=ajouter).pack(side='right')

    bas = ttk.Frame(racine, padding=8)
    bas.pack(fill='x')
    ttk.Button(bas, text='Ouvrir un XXAA.TXT existant…', command=ouvrir_xxaa).pack(side='left')
    ttk.Button(bas, text='Tout effacer', command=tout_effacer).pack(side='left', padx=4)
    ttk.Button(bas, text='Enregistrer toutes les localités…', command=enregistrer_tout).pack(side='right')
    ttk.Button(bas, text='Enregistrer cette localité…', command=enregistrer).pack(side='right', padx=4)

    actualiser()
    racine.mainloop()


# ---------------------------------------------------------------------------
def main(argv: list[str]) -> int:
    if not argv:
        fenetre()
        return 0
    p = argparse.ArgumentParser(description='Convertit des horaires de marées en fichier XXAA.TXT pour l\'horloge.')
    p.add_argument('sources', nargs='*', type=Path, help='fichiers .txt, .csv, .odt ou .pdf')
    p.add_argument('--code', choices=list(LOCALITES), help='localité')
    p.add_argument('--annee', required=True, type=int)
    p.add_argument('--utc', action='store_true', help='heures de la source en UTC')
    p.add_argument('-o', '--sortie', type=Path, help='fichier produit (défaut : XXAA.TXT)')
    p.add_argument('--annuaire', type=Path, help='annuaire de plusieurs localités (.odt ou texte)')
    p.add_argument('-d', '--dossier', type=Path, default=Path('.'), help='dossier des fichiers de l\'annuaire')
    a = p.parse_args(argv)
    if a.annuaire:
        res, lecture = analyser_annuaire(lire_fichier(a.annuaire), a.annee)
        for l in lecture:
            print(l, file=sys.stderr)
        for c, ms in res.items():
            ms = [m for m in ms if m.dt.year == a.annee]
            if not ms:
                continue
            for l in verifier(ms):
                print(f'{LOCALITES[c]} : {l}', file=sys.stderr)
            sortie = a.dossier / f'{c}{a.annee % 100:02d}.TXT'
            sortie.write_text(ecrire(ms, c, a.annee), encoding='ascii', newline='\n')
            print(f'{sortie} : {len(ms)} marées ({LOCALITES[c]}).')
        return 0
    if not a.sources or not a.code:
        p.error('indiquez --code et au moins un fichier source, ou --annuaire')
    marees: list[Maree] = []
    for s in a.sources:
        lues, lecture = analyser(lire_fichier(s), a.annee, a.utc)
        for l in lecture:
            print(f'{s.name} : {l}', file=sys.stderr)
        marees = fusionner(marees, lues)
    for l in verifier(marees):
        print(l, file=sys.stderr)
    sortie = a.sortie or Path(f'{a.code}{a.annee % 100:02d}.TXT')
    sortie.write_text(ecrire(marees, a.code, a.annee), encoding='ascii', newline='\n')
    print(f'{sortie} : {sum(1 for m in marees if m.dt.year == a.annee)} marées.')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
